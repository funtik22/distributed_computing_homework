#include <mpi.h>
#include <stdlib.h>

#include "matvec.h"
#include "parallel.h"

typedef struct {
    int *counts;
    int *offsets;
} Layout;

static Layout allocate_layout(int size)
{
    const Layout layout = {
        .counts = allocate_array(size, sizeof(*layout.counts)),
        .offsets = allocate_array(size, sizeof(*layout.offsets))
    };
    return layout;
}

static void free_layout(Layout layout)
{
    free(layout.offsets);
    free(layout.counts);
}

static int axis_rank(MPI_Comm axis, int coordinate)
{
    int rank;
    MPI_Cart_rank(axis, &coordinate, &rank);
    return rank;
}

static Layout split_layout(int length, int parts, int scale, MPI_Comm axis)
{
    const Layout layout = allocate_layout(parts);
    for (int i = 0; i < parts; ++i) {
        const Slice slice = split_dimension(length, parts, i);
        const int rank = axis == MPI_COMM_NULL ? i : axis_rank(axis, i);
        layout.counts[rank] = slice.count * scale;
        layout.offsets[rank] = slice.offset * scale;
    }
    return layout;
}

static void multiply_rows(const Config *cfg, int rank, int processes,
                          const double *a, double *x, double *y)
{
    const Slice rows = split_dimension(cfg->m, processes, rank);
    const int elements = rows.count * cfg->n;
    double *local_a = allocate_array(elements, sizeof(*local_a));
    double *local_x = rank == 0 ? x : allocate_array(cfg->n, sizeof(*local_x));
    double *local_y = allocate_array(rows.count, sizeof(*local_y));
    Layout matrix = {0};
    Layout result = {0};
    if (rank == 0) {
        matrix = split_layout(cfg->m, processes, cfg->n, MPI_COMM_NULL);
        result = split_layout(cfg->m, processes, 1, MPI_COMM_NULL);
    }

    MPI_Scatterv(a, matrix.counts, matrix.offsets, MPI_DOUBLE,
                 local_a, elements, MPI_DOUBLE, 0, MPI_COMM_WORLD);
    MPI_Bcast(local_x, cfg->n, MPI_DOUBLE, 0, MPI_COMM_WORLD);
    multiply_block(local_a, local_x, local_y, rows.count, cfg->n);
    MPI_Gatherv(local_y, rows.count, MPI_DOUBLE,
                y, result.counts, result.offsets, MPI_DOUBLE, 0, MPI_COMM_WORLD);

    free_layout(result);
    free_layout(matrix);
    free(local_y);
    if (rank != 0) {
        free(local_x);
    }
    free(local_a);
}

static void scatter_packed_matrix(const Config *cfg, const double *a,
                                  double *local_a, int elements,
                                  int grid_rows, int grid_cols,
                                  MPI_Comm cart, int rank, int root)
{
    const int processes = grid_rows * grid_cols;
    const MPI_Comm comm = cart == MPI_COMM_NULL ? MPI_COMM_WORLD : cart;
    double *packed = NULL;
    Layout matrix = {0};
    if (rank == root) {
        packed = allocate_array((size_t)cfg->m * cfg->n, sizeof(*packed));
        matrix = allocate_layout(processes);
        int offset = 0;
        for (int dest = 0; dest < processes; ++dest) {
            int coords[2] = {0, dest};
            if (cart != MPI_COMM_NULL) {
                MPI_Cart_coords(cart, dest, 2, coords);
            }
            const Slice rows = split_dimension(cfg->m, grid_rows, coords[0]);
            const Slice cols = split_dimension(cfg->n, grid_cols, coords[1]);
            pack_block(a, cfg->n, rows, cols, packed + offset);
            matrix.counts[dest] = rows.count * cols.count;
            matrix.offsets[dest] = offset;
            offset += matrix.counts[dest];
        }
    }

    MPI_Scatterv(packed, matrix.counts, matrix.offsets, MPI_DOUBLE,
                 local_a, elements, MPI_DOUBLE, root, comm);
    free_layout(matrix);
    free(packed);
}

static void multiply_cols(const Config *cfg, int rank, int processes,
                          const double *a, const double *x, double *y)
{
    const Slice cols = split_dimension(cfg->n, processes, rank);
    const int elements = cfg->m * cols.count;
    double *local_a = allocate_array(elements, sizeof(*local_a));
    double *local_x = allocate_array(cols.count, sizeof(*local_x));
    double *local_y = allocate_array(cfg->m, sizeof(*local_y));
    Layout vector = {0};
    if (rank == 0) {
        vector = split_layout(cfg->n, processes, 1, MPI_COMM_NULL);
    }

    scatter_packed_matrix(cfg, a, local_a, elements, 1, processes,
                          MPI_COMM_NULL, rank, 0);
    MPI_Scatterv(x, vector.counts, vector.offsets, MPI_DOUBLE,
                 local_x, cols.count, MPI_DOUBLE, 0, MPI_COMM_WORLD);
    multiply_block(local_a, local_x, local_y, cfg->m, cols.count);
    MPI_Reduce(local_y, y, cfg->m, MPI_DOUBLE, MPI_SUM, 0, MPI_COMM_WORLD);

    free_layout(vector);
    free(local_y);
    free(local_x);
    free(local_a);
}

static void distribute_block_vector(const double *x, double *local_x, Slice cols,
                                    int n, int grid_cols, const int coords[2],
                                    MPI_Comm row_comm, MPI_Comm col_comm,
                                    int row_root, int col_root)
{
    if (coords[0] == 0) {
        Layout vector = {0};
        if (coords[1] == 0) {
            vector = split_layout(n, grid_cols, 1, row_comm);
        }
        MPI_Scatterv(x, vector.counts, vector.offsets, MPI_DOUBLE,
                     local_x, cols.count, MPI_DOUBLE, row_root, row_comm);
        free_layout(vector);
    }
    MPI_Bcast(local_x, cols.count, MPI_DOUBLE, col_root, col_comm);
}

static void collect_block_result(double *local_y, double *y, Slice rows,
                                 int m, int grid_rows, const int coords[2],
                                 MPI_Comm row_comm, MPI_Comm col_comm,
                                 int row_root, int col_root)
{
    if (coords[1] != 0) {
        MPI_Reduce(local_y, NULL, rows.count, MPI_DOUBLE, MPI_SUM,
                   row_root, row_comm);
        return;
    }
    MPI_Reduce(MPI_IN_PLACE, local_y, rows.count, MPI_DOUBLE, MPI_SUM,
               row_root, row_comm);

    Layout result = {0};
    if (coords[0] == 0) {
        result = split_layout(m, grid_rows, 1, col_comm);
    }
    MPI_Gatherv(local_y, rows.count, MPI_DOUBLE,
                y, result.counts, result.offsets, MPI_DOUBLE, col_root, col_comm);
    free_layout(result);
}

static void multiply_blocks(const Config *cfg, int processes, const double *a,
                            const double *x, double *y)
{
    int dims[2] = {0, 0};
    const int periods[2] = {0, 0};
    const int keep_cols[2] = {0, 1};
    const int keep_rows[2] = {1, 0};
    const int origin[2] = {0, 0};
    MPI_Comm cart;
    MPI_Comm row_comm;
    MPI_Comm col_comm;
    MPI_Dims_create(processes, 2, dims);
    MPI_Cart_create(MPI_COMM_WORLD, 2, dims, periods, 0, &cart);
    MPI_Cart_sub(cart, keep_cols, &row_comm);
    MPI_Cart_sub(cart, keep_rows, &col_comm);

    int rank;
    int root;
    int coords[2];
    MPI_Comm_rank(cart, &rank);
    MPI_Cart_coords(cart, rank, 2, coords);
    MPI_Cart_rank(cart, origin, &root);
    const int row_root = axis_rank(row_comm, 0);
    const int col_root = axis_rank(col_comm, 0);
    const Slice rows = split_dimension(cfg->m, dims[0], coords[0]);
    const Slice cols = split_dimension(cfg->n, dims[1], coords[1]);
    const int elements = rows.count * cols.count;
    double *local_a = allocate_array(elements, sizeof(*local_a));
    double *local_x = allocate_array(cols.count, sizeof(*local_x));
    double *local_y = allocate_array(rows.count, sizeof(*local_y));

    scatter_packed_matrix(cfg, a, local_a, elements, dims[0], dims[1],
                          cart, rank, root);
    distribute_block_vector(x, local_x, cols, cfg->n, dims[1], coords,
                            row_comm, col_comm, row_root, col_root);
    multiply_block(local_a, local_x, local_y, rows.count, cols.count);
    collect_block_result(local_y, y, rows, cfg->m, dims[0], coords,
                         row_comm, col_comm, row_root, col_root);

    free(local_y);
    free(local_x);
    free(local_a);
    MPI_Comm_free(&col_comm);
    MPI_Comm_free(&row_comm);
    MPI_Comm_free(&cart);
}

void multiply_parallel(const Config *cfg, int rank, int processes,
                       const double *a, double *x, double *y)
{
    switch (cfg->mode) {
    case MODE_ROWS:
        multiply_rows(cfg, rank, processes, a, x, y);
        break;
    case MODE_COLS:
        multiply_cols(cfg, rank, processes, a, x, y);
        break;
    case MODE_BLOCKS:
        multiply_blocks(cfg, processes, a, x, y);
        break;
    case MODE_SEQ:
        break;
    }
}
