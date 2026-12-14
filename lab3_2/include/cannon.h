#ifndef MATMUL_CANNON_H
#define MATMUL_CANNON_H

#include <stdbool.h>

bool cannon_multiply(const double *a, const double *b, double *c,
                     int n, int grid_side, double *seconds);

#endif
