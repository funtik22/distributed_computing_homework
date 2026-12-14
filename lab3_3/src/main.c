#include <stdio.h>
#include <stdlib.h>

#include "output.h"

static int run(int argc, char *argv[], int rank, int processes)
{
    Config cfg;
    if (!cli_parse(argc, argv, &cfg)) {
        if (rank == 0) {
            cli_print_usage(argv[0]);
        }
        return EXIT_FAILURE;
    }

    Topology topology = {.dims = {1, 1}};
    if (!cfg.parallel && processes != 1) {
        if (rank == 0) {
            fprintf(stderr, "Sequential mode requires one process\n");
        }
        return EXIT_FAILURE;
    }
    if (cfg.parallel && !topology_init(&topology, processes, cfg.n - 2)) {
        if (rank == 0) {
            fprintf(stderr, "Process grid %d x %d creates empty blocks for N=%d\n",
                    topology.dims[0], topology.dims[1], cfg.n);
        }
        return EXIT_FAILURE;
    }

    Grid grid;
    if (!grid_init(&grid, cfg.n, topology.dims, topology.coords)) {
        fprintf(stderr, "Rank %d cannot allocate its block for N=%d\n", rank, cfg.n);
        MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
        return EXIT_FAILURE;
    }
    if (cfg.parallel) {
        exchange_init(&topology, &grid);
    }

    const SolveResult result = solve(&grid, &cfg, &topology);
    if (rank == 0) {
        print_result(&cfg, &topology, processes, &result);
    }

    if (cfg.parallel) {
        topology_free(&topology);
    }
    grid_free(&grid);
    return EXIT_SUCCESS;
}

int main(int argc, char *argv[])
{
    MPI_Init(&argc, &argv);
    int rank, processes;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &processes);
    const int status = run(argc, argv, rank, processes);
    MPI_Finalize();
    return status;
}
