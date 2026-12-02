#ifndef LAB2_OPTION_OPTION_H
#define LAB2_OPTION_OPTION_H

#include "generator.h"

typedef struct {
    double s0;
    double strike;
    double maturity;
    double rate;
    double sigma;
} Option;

double black_scholes_call(const Option *option);
double option_price_seq(const Option *option, GeneratorKind kind,
                        uint64_t seed, uint64_t npoints);
double option_price_parallel(const Option *option, GeneratorKind kind,
                             uint64_t seed, uint64_t npoints,
                             int nthreads, int *actual_threads);

#endif
