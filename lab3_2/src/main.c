#include "benchmark.h"
#include "cli.h"

#include <mpi.h>
#include <stdlib.h>

int main(int argc, char **argv)
{
    MPI_Init(&argc, &argv);

    int rank;
    int processes;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &processes);

    struct options options;
    if (rank == 0) {
        options = parse_options(argc, argv, processes);
    }
    MPI_Bcast(&options.n, 1, MPI_INT, 0, MPI_COMM_WORLD);
    MPI_Bcast(&options.grid_side, 1, MPI_INT, 0, MPI_COMM_WORLD);

    int status = EXIT_FAILURE;
    if (options.n > 0) {
        status = run_benchmark(options.n, options.grid_side, rank);
    }
    MPI_Finalize();
    return status;
}
