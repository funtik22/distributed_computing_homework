#ifndef LAB2_MONTE_MONTE_CARLO_H
#define LAB2_MONTE_MONTE_CARLO_H

#include <stdint.h>

uint64_t monte_carlo_seq(uint64_t npoints);
uint64_t monte_carlo_parallel(uint64_t npoints, int nthreads, int *actual_threads);

#endif
