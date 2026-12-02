#ifndef DIRIHLE_GRID_H
#define DIRIHLE_GRID_H

#include <stdbool.h>
#include <stddef.h>

typedef struct {
    size_t n;
    double h;
    double *u;
    double *scaled_source;
} Grid;

bool grid_init(Grid *grid, size_t n);
void grid_free(Grid *grid);

#endif
