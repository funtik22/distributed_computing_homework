#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>

#include "benchmark.h"

int main(int argc, char *argv[])
{
    MPI_Init(&argc, &argv);
    int rank;
    int processes;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &processes);

    Config cfg;
    int status = EXIT_FAILURE;
    if (!cli_parse(argc, argv, &cfg)) {
        if (rank == 0) {
            cli_print_usage(argv[0]);
        }
    } else if (cfg.mode == MODE_SEQ && processes != 1) {
        if (rank == 0) {
            fprintf(stderr, "The seq mode requires one process.\n");
        }
    } else {
        benchmark_run(&cfg, rank, processes);
        status = EXIT_SUCCESS;
    }

    MPI_Finalize();
    return status;
}
