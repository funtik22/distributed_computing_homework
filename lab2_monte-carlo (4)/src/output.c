#include <inttypes.h>
#include <math.h>
#include <stdio.h>

#include "output.h"

void print_result(const Config *cfg, int threads, double analytical,
                  double estimate, double elapsed)
{
    printf("generator=%s npoints=%" PRIu64 " mode=%s threads=%d",
           cfg->generator == GENERATOR_MCG59 ? "mcg59" : "sobol",
           cfg->npoints, cfg->parallel ? "omp" : "seq", threads);
    if (cfg->generator == GENERATOR_MCG59) {
        printf(" seed=%" PRIu64, cfg->seed);
    }
    printf("\nanalytical=%.17g estimate=%.17g abs_error=%.17g time_s=%.12f\n",
           analytical, estimate, fabs(estimate - analytical), elapsed);
}
