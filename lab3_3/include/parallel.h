#ifndef DIRICHLET_PARALLEL_H
#define DIRICHLET_PARALLEL_H

#include <mpi.h>

#include "grid.h"

typedef struct {
    MPI_Comm comm;
    MPI_Datatype column;
    int dims[2];
    int coords[2];
    int up;
    int down;
    int left;
    int right;
} Topology;

bool topology_init(Topology *topology, int processes, int interior);
void topology_free(Topology *topology);
void exchange_init(Topology *topology, const Grid *grid);
void exchange_old(const Topology *topology, Grid *grid);
void receive_wave(const Topology *topology, Grid *grid);
void send_wave(const Topology *topology, const Grid *grid);

#endif
