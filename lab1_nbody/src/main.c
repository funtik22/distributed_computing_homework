#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "bodies.h"
#include "cli.h"
#include "input.h"
#include "output.h"
#include "simulation.h"
#include "timer.h"

static const char OUTPUT_PATH[] = "trajectories.csv";
static const double STEP_EPSILON = 1e-9;

int main(int argc, char *argv[])
{
    Config cfg;
    if (!cli_parse(argc, argv, &cfg)) {
        cli_print_usage(argc > 0 ? argv[0] : "program");
        return EXIT_FAILURE;
    }

    Bodies bodies;
    if (!read_bodies(cfg.input_file, &bodies)) {
        return EXIT_FAILURE;
    }
    const size_t nbodies = bodies.n;
    const size_t nsteps = (size_t)ceil(cfg.t_end / cfg.dt - STEP_EPSILON);

    Output output;
    if (!output_open(&output, OUTPUT_PATH, nbodies)) {
        bodies_free(&bodies);
        return EXIT_FAILURE;
    }

    SimulationStats stats = { 0.0, 0.0 };
    double sim_start, sim_end;
    GET_TIME(sim_start);
    const bool ok = simulation_run(&bodies, cfg.nthreads, cfg.dt, nsteps, &output, &stats);
    GET_TIME(sim_end);

    const bool closed = output_close(&output);
    bodies_free(&bodies);
    if (!ok || !closed) {
        return EXIT_FAILURE;
    }

    stats.compute_time = (sim_end - sim_start) - stats.io_time;
    fprintf(stderr, "threads=%u bodies=%zu steps=%zu compute_time=%.6f io_time=%.6f\n",
            cfg.nthreads, nbodies, nsteps, stats.compute_time, stats.io_time);
    return EXIT_SUCCESS;
}
