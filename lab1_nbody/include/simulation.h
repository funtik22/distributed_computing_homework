#ifndef SIMULATION_H
#define SIMULATION_H

#include <stdbool.h>
#include <stddef.h>

#include "bodies.h"
#include "output.h"

typedef struct {
    double compute_time;
    double io_time;
} SimulationStats;

bool simulation_run(Bodies *bodies, unsigned nthreads, double dt, size_t nsteps,
                    Output *output, SimulationStats *stats);

#endif
