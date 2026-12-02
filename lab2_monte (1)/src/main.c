#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>

#include <omp.h>

#include "cli.h"
#include "monte_carlo.h"

int main(int argc, char *argv[])
{
    Config cfg;
    if (!cli_parse(argc, argv, &cfg)) {
        cli_print_usage(argv[0]);
        return EXIT_FAILURE;
    }

    omp_set_dynamic(0);

    const double seq_start = omp_get_wtime();
    const uint64_t seq_hits = monte_carlo_seq(cfg.npoints);
    const double seq_time = omp_get_wtime() - seq_start;

    int actual_threads;
    const double par_start = omp_get_wtime();
    const uint64_t par_hits = monte_carlo_parallel(cfg.npoints, cfg.nthreads,
                                                  &actual_threads);
    const double par_time = omp_get_wtime() - par_start;

    printf("points=%" PRIu64 " requested_threads=%d threads=%d\n",
           cfg.npoints, cfg.nthreads, actual_threads);
    printf("seq_hits=%" PRIu64 " seq_pi=%.10f seq_time=%.9f\n",
           seq_hits, 4.0 * seq_hits / cfg.npoints, seq_time);
    printf("par_hits=%" PRIu64 " par_pi=%.10f par_time=%.9f\n",
           par_hits, 4.0 * par_hits / cfg.npoints, par_time);

    return EXIT_SUCCESS;
}
