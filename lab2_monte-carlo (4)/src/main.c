#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include <omp.h>

#include "cli.h"
#include "output.h"

int main(int argc, char *argv[])
{
    Config cfg;
    if (!cli_parse(argc, argv, &cfg)) {
        cli_print_usage(argv[0]);
        return EXIT_FAILURE;
    }

    const double analytical = black_scholes_call(&cfg.option);
    omp_set_dynamic(0);
    int threads = 1;
    const double start = omp_get_wtime();
    const double estimate = cfg.parallel
        ? option_price_parallel(&cfg.option, cfg.generator, cfg.seed,
                                cfg.npoints, cfg.nthreads, &threads)
        : option_price_seq(&cfg.option, cfg.generator, cfg.seed, cfg.npoints);
    const double elapsed = omp_get_wtime() - start;

    if (!isfinite(analytical) || !isfinite(estimate)) {
        fputs("Option parameters exceed the numerical range of the model.\n", stderr);
        return EXIT_FAILURE;
    }
    print_result(&cfg, threads, analytical, estimate, elapsed);
    return EXIT_SUCCESS;
}
