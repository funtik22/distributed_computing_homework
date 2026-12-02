#ifndef DIRIHLE_SOLVER_H
#define DIRIHLE_SOLVER_H

#include "cli.h"
#include "grid.h"

typedef struct {
    size_t iterations;
    double max_delta;
    int threads;
    bool converged;
} SolveResult;

SolveResult solve_sequential(Grid *grid, const Config *cfg);
SolveResult solve_parallel(Grid *grid, const Config *cfg);

#endif
