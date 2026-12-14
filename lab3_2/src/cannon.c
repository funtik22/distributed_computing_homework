#include "cannon.h"
#include "matrix.h"
#include "multiply.h"

#include <mpi.h>
#include <stdlib.h>

enum {
    ROW_AXIS = 0,
    COLUMN_AXIS = 1,
    SHIFT_A_TAG = 0,
    SHIFT_B_TAG = 1
};

struct grid {
    MPI_Comm comm;
    MPI_Datatype block_row;
    int side;
    int block_side;
    int rank;
    int coords[2];
};

static struct grid create_grid(int side, int n)
{
    struct grid grid = {.side = side, .block_side = n / side};
    int dimensions[2] = {side, side};
    int periods[2] = {1, 1};

    MPI_Cart_create(MPI_COMM_WORLD, 2, dimensions, periods, 0, &grid.comm);
    MPI_Comm_rank(grid.comm, &grid.rank);
    MPI_Cart_coords(grid.comm, grid.rank, 2, grid.coords);
    MPI_Type_contiguous(grid.block_side, MPI_DOUBLE, &grid.block_row);
    MPI_Type_commit(&grid.block_row);
    return grid;
}

static size_t block_offset(const struct grid *grid, int rank, int n)
{
    int coords[2];
    MPI_Cart_coords(grid->comm, rank, 2, coords);
    return ((size_t)coords[ROW_AXIS] * n + coords[COLUMN_AXIS]) *
           grid->block_side;
}

static void scatter_matrix(const struct grid *grid, const double *matrix,
                           int n, double *packed, double *block)
{
    int side = grid->block_side;
    size_t elements = (size_t)side * side;

    if (grid->rank == 0) {
        for (int rank = 0; rank < grid->side * grid->side; ++rank) {
            matrix_copy_square(packed + (size_t)rank * elements, side,
                               matrix + block_offset(grid, rank, n), n, side);
        }
    }
    MPI_Scatter(packed, side, grid->block_row, block, side, grid->block_row,
                0, grid->comm);
}

static void gather_matrix(const struct grid *grid, const double *block,
                          int n, double *packed, double *matrix)
{
    int side = grid->block_side;
    size_t elements = (size_t)side * side;

    MPI_Gather(block, side, grid->block_row, packed, side, grid->block_row,
               0, grid->comm);
    if (grid->rank == 0) {
        for (int rank = 0; rank < grid->side * grid->side; ++rank) {
            matrix_copy_square(matrix + block_offset(grid, rank, n), n,
                               packed + (size_t)rank * elements, side, side);
        }
    }
}

static void shift_block(const struct grid *grid, double *block, int axis,
                        int displacement, int tag)
{
    if (displacement == 0) {
        return;
    }

    int source;
    int destination;
    MPI_Cart_shift(grid->comm, axis, displacement, &source, &destination);
    MPI_Sendrecv_replace(block, grid->block_side, grid->block_row,
                         destination, tag, source, tag, grid->comm,
                         MPI_STATUS_IGNORE);
}

static void multiply_blocks(const struct grid *grid, double *a, double *b,
                            double *c)
{
    shift_block(grid, a, COLUMN_AXIS, -grid->coords[ROW_AXIS], SHIFT_A_TAG);
    shift_block(grid, b, ROW_AXIS, -grid->coords[COLUMN_AXIS], SHIFT_B_TAG);

    for (int step = 0; step < grid->side; ++step) {
        multiply_add(a, b, c, grid->block_side);
        if (step + 1 < grid->side) {
            shift_block(grid, a, COLUMN_AXIS, -1, SHIFT_A_TAG);
            shift_block(grid, b, ROW_AXIS, -1, SHIFT_B_TAG);
        }
    }
}

bool cannon_multiply(const double *a, const double *b, double *c,
                     int n, int grid_side, double *seconds)
{
    struct grid grid = create_grid(grid_side, n);
    double *local_a = matrix_alloc(grid.block_side);
    double *local_b = matrix_alloc(grid.block_side);
    double *local_c = matrix_alloc(grid.block_side);
    double *packed = grid.rank == 0 ? matrix_alloc(n) : NULL;

    int local_ready = local_a && local_b && local_c && (grid.rank != 0 || packed);
    int all_ready;
    MPI_Allreduce(&local_ready, &all_ready, 1, MPI_INT, MPI_MIN, grid.comm);
    if (all_ready) {
        matrix_zero(local_c, grid.block_side);
        MPI_Barrier(grid.comm);
        double start = MPI_Wtime();

        scatter_matrix(&grid, a, n, packed, local_a);
        scatter_matrix(&grid, b, n, packed, local_b);
        multiply_blocks(&grid, local_a, local_b, local_c);
        gather_matrix(&grid, local_c, n, packed, c);

        double elapsed = MPI_Wtime() - start;
        MPI_Reduce(&elapsed, seconds, 1, MPI_DOUBLE, MPI_MAX, 0, grid.comm);
    }

    free(packed);
    free(local_c);
    free(local_b);
    free(local_a);
    MPI_Type_free(&grid.block_row);
    MPI_Comm_free(&grid.comm);
    return all_ready != 0;
}
