#include <stdio.h>

#include "output.h"

bool grid_write_csv(const char *path, const Grid *grid)
{
    FILE *file = fopen(path, "w");
    if (file == NULL) {
        perror(path);
        return false;
    }

    bool ok = fputs("x,y,u\n", file) != EOF;
    for (size_t row = 0; ok && row < grid->n; ++row) {
        for (size_t col = 0; col < grid->n; ++col) {
            if (fprintf(file, "%.17g,%.17g,%.17g\n", col * grid->h, row * grid->h,
                        grid->u[row * grid->n + col]) < 0) {
                ok = false;
                break;
            }
        }
    }

    if (fclose(file) != 0) {
        ok = false;
    }
    if (!ok) {
        fprintf(stderr, "Cannot write temperature grid to %s\n", path);
    }
    return ok;
}

void print_result(const Config *cfg, const SolveResult *result, double seconds)
{
    printf("mode=%s n=%zu block_rows=%zu block_cols=%zu threads=%d "
           "iterations=%zu max_delta=%.17g converged=%d seconds=%.9f\n",
           cfg->parallel ? "omp" : "seq", cfg->n, cfg->block_rows, cfg->block_cols,
           result->threads, result->iterations, result->max_delta,
           (int)result->converged, seconds);
}
