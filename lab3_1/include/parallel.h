#ifndef MATVEC_PARALLEL_H
#define MATVEC_PARALLEL_H

#include "cli.h"

void multiply_parallel(const Config *cfg, int rank, int processes,
                       const double *a, double *x, double *y);

#endif
