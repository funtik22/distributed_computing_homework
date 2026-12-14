#include <stdint.h>
#include <stdlib.h>

#include "grid.h"

static const double boundary_temperature = 20.0;

static double heat_source(double x, double y)
{
    return -2.0 * (x * (1.0 - x) + y * (1.0 - y));
}

static int split_axis(int interior, int parts, int coord, int *start)
{
    const int base = interior / parts;
    const int remainder = interior % parts;
    *start = 1 + coord * base + (coord < remainder ? coord : remainder);
    return base + (coord < remainder);
}

bool grid_init(Grid *grid, int n, const int dims[2], const int coords[2])
{
    int row_start, col_start;
    const int rows = split_axis(n - 2, dims[0], coords[0], &row_start);
    const int cols = split_axis(n - 2, dims[1], coords[1], &col_start);
    const int stride = cols + 2;
    const size_t height = (size_t)rows + 2;
    *grid = (Grid){.rows = rows, .cols = cols, .stride = stride};
    if (height > SIZE_MAX / sizeof(double) / (size_t)stride) {
        return false;
    }

    const size_t count = height * (size_t)stride;
    grid->u = malloc(count * sizeof(double));
    grid->scaled_source = malloc(count * sizeof(double));
    if (grid->u == NULL || grid->scaled_source == NULL) {
        grid_free(grid);
        return false;
    }

    for (size_t i = 0; i < count; ++i) {
        grid->u[i] = boundary_temperature;
    }

    const double h = 1.0 / (double)(n - 1);
    for (int row = 1; row <= rows; ++row) {
        for (int col = 1; col <= cols; ++col) {
            const size_t index = (size_t)row * stride + col;
            const double x = (col_start + col - 1) * h;
            const double y = (row_start + row - 1) * h;
            grid->scaled_source[index] = h * h * heat_source(x, y);
        }
    }
    return true;
}

void grid_free(Grid *grid)
{
    free(grid->scaled_source);
    free(grid->u);
}
