#ifndef DIRICHLET_SOLVER_H
#define DIRICHLET_SOLVER_H

#include "cli.h"
#include "parallel.h"

typedef struct {
    int iterations;
    double max_delta;
    bool converged;
    double seconds;
} SolveResult;

SolveResult solve(Grid *grid, const Config *cfg, const Topology *topology);

#endif
