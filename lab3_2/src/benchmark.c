#include "benchmark.h"
#include "cannon.h"
#include "matrix.h"
#include "multiply.h"
#include "output.h"

#include <mpi.h>
#include <stdlib.h>

static double sequential_time(const double *a, const double *b, double *c, int n)
{
    matrix_zero(c, n);
    MPI_Barrier(MPI_COMM_WORLD);
    double start = MPI_Wtime();
    multiply_add(a, b, c, n);
    return MPI_Wtime() - start;
}

int run_benchmark(int n, int grid_side, int rank)
{
    double *a = NULL;
    double *b = NULL;
    double *c = NULL;
    int ready = 0;
    if (rank == 0) {
        a = matrix_alloc(n);
        b = matrix_alloc(n);
        c = matrix_alloc(n);
        ready = a && b && c;
        if (ready) {
            matrix_generate(a, b, n);
        }
    }
    MPI_Bcast(&ready, 1, MPI_INT, 0, MPI_COMM_WORLD);

    double seconds = 0.0;
    if (ready) {
        if (grid_side == 0) {
            seconds = sequential_time(a, b, c, n);
        } else {
            ready = cannon_multiply(a, b, c, n, grid_side, &seconds);
        }
    }

    if (rank == 0) {
        if (ready) {
            print_result(n, grid_side, seconds, c);
        } else {
            print_allocation_error();
        }
    }
    free(c);
    free(b);
    free(a);
    return ready ? EXIT_SUCCESS : EXIT_FAILURE;
}
