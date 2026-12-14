#ifndef DIRICHLET_GRID_H
#define DIRICHLET_GRID_H

#include <stdbool.h>

typedef struct {
    int rows;
    int cols;
    int stride;
    double *u;
    double *scaled_source;
} Grid;

bool grid_init(Grid *grid, int n, const int dims[2], const int coords[2]);
void grid_free(Grid *grid);

#endif
