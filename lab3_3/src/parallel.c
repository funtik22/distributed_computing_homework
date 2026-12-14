#include <stddef.h>

#include "parallel.h"

enum {
    OLD_ROW,
    OLD_COLUMN,
    WAVE_ROW,
    WAVE_COLUMN
};

bool topology_init(Topology *topology, int processes, int interior)
{
    topology->dims[0] = 0;
    topology->dims[1] = 0;
    MPI_Dims_create(processes, 2, topology->dims);
    if (topology->dims[0] > interior || topology->dims[1] > interior) {
        return false;
    }

    const int periods[2] = {0, 0};
    MPI_Cart_create(MPI_COMM_WORLD, 2, topology->dims, periods, 0, &topology->comm);

    int rank;
    MPI_Comm_rank(topology->comm, &rank);
    MPI_Cart_coords(topology->comm, rank, 2, topology->coords);
    MPI_Cart_shift(topology->comm, 0, 1, &topology->up, &topology->down);
    MPI_Cart_shift(topology->comm, 1, 1, &topology->left, &topology->right);
    return true;
}

void topology_free(Topology *topology)
{
    MPI_Type_free(&topology->column);
    MPI_Comm_free(&topology->comm);
}

void exchange_init(Topology *topology, const Grid *grid)
{
    MPI_Type_vector(grid->rows, 1, grid->stride, MPI_DOUBLE, &topology->column);
    MPI_Type_commit(&topology->column);
}

void exchange_old(const Topology *topology, Grid *grid)
{
    const size_t stride = grid->stride;
    double *u = grid->u;

    MPI_Sendrecv(u + stride + 1, grid->cols, MPI_DOUBLE, topology->up, OLD_ROW,
                 u + (grid->rows + 1) * stride + 1, grid->cols, MPI_DOUBLE,
                 topology->down, OLD_ROW, topology->comm, MPI_STATUS_IGNORE);
    MPI_Sendrecv(u + stride + 1, 1, topology->column, topology->left, OLD_COLUMN,
                 u + stride + grid->cols + 1, 1, topology->column,
                 topology->right, OLD_COLUMN, topology->comm, MPI_STATUS_IGNORE);
}

void receive_wave(const Topology *topology, Grid *grid)
{
    const size_t stride = grid->stride;
    MPI_Recv(grid->u + 1, grid->cols, MPI_DOUBLE, topology->up, WAVE_ROW,
             topology->comm, MPI_STATUS_IGNORE);
    MPI_Recv(grid->u + stride, 1, topology->column, topology->left, WAVE_COLUMN,
             topology->comm, MPI_STATUS_IGNORE);
}

void send_wave(const Topology *topology, const Grid *grid)
{
    const size_t stride = grid->stride;
    MPI_Request requests[2];

    MPI_Isend(grid->u + grid->rows * stride + 1, grid->cols, MPI_DOUBLE,
              topology->down, WAVE_ROW, topology->comm, &requests[0]);
    MPI_Isend(grid->u + stride + grid->cols, 1, topology->column,
              topology->right, WAVE_COLUMN, topology->comm, &requests[1]);
    MPI_Waitall(2, requests, MPI_STATUSES_IGNORE);
}
