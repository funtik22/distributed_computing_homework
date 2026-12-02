#include <stdint.h>
#include <stdlib.h>

#include "grid.h"

static const double boundary_temperature = 20.0;

static double heat_source(double x, double y)
{
    return -2.0 * (x * (1.0 - x) + y * (1.0 - y));
}

bool grid_init(Grid *grid, size_t n)
{
    if (n > SIZE_MAX / sizeof(double) / n) {
        return false;
    }

    const size_t count = n * n;
    const double h = 1.0 / (double)(n - 1);
    *grid = (Grid){
        .n = n,
        .h = h,
        .u = malloc(count * sizeof(double)),
        .scaled_source = malloc(count * sizeof(double))
    };
    if (grid->u == NULL || grid->scaled_source == NULL) {
        grid_free(grid);
        return false;
    }

    for (size_t row = 0; row < n; ++row) {
        for (size_t col = 0; col < n; ++col) {
            const size_t index = row * n + col;
            grid->u[index] = boundary_temperature;
            grid->scaled_source[index] = h * h * heat_source(col * h, row * h);
        }
    }
    return true;
}

void grid_free(Grid *grid)
{
    free(grid->scaled_source);
    free(grid->u);
}
