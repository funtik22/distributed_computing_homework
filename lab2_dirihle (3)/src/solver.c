#include <math.h>
#include <omp.h>

#include "solver.h"

static size_t min_size(size_t a, size_t b)
{
    return a < b ? a : b;
}

static double sweep_block(Grid *grid, size_t row_start, size_t row_end,
                          size_t col_start, size_t col_end)
{
    const size_t n = grid->n;
    double *u = grid->u;
    const double *source = grid->scaled_source;
    double max_delta = 0.0;

    for (size_t row = row_start; row < row_end; ++row) {
        for (size_t col = col_start; col < col_end; ++col) {
            const size_t index = row * n + col;
            const double old = u[index];
            u[index] = 0.25 * (u[index - n] + u[index + n] +
                               u[index - 1] + u[index + 1] - source[index]);
            const double delta = fabs(u[index] - old);
            if (delta > max_delta) {
                max_delta = delta;
            }
        }
    }
    return max_delta;
}

SolveResult solve_sequential(Grid *grid, const Config *cfg)
{
    SolveResult result = {.threads = 1};
    const size_t end = grid->n - 1;

    do {
        result.max_delta = sweep_block(grid, 1, end, 1, end);
        ++result.iterations;
        result.converged = result.max_delta <= cfg->eps;
    } while (!result.converged && result.iterations < cfg->max_iterations);

    return result;
}

SolveResult solve_parallel(Grid *grid, const Config *cfg)
{
    SolveResult result = {0};
    const size_t end = grid->n - 1;
    const size_t block_rows = 1 + (end - 2) / cfg->block_rows;
    const size_t block_cols = 1 + (end - 2) / cfg->block_cols;
    const size_t diagonals = block_rows + block_cols - 1;
    double max_delta = 0.0;
    bool done = false;

    omp_set_dynamic(0);
    #pragma omp parallel default(none) num_threads(cfg->threads) \
        shared(grid, cfg, result, end, block_rows, block_cols, diagonals, max_delta, done)
    {
        #pragma omp single nowait
        result.threads = omp_get_num_threads();

        do {
            for (size_t diag = 0; diag < diagonals; ++diag) {
                const size_t first = diag < block_cols ? 0 : diag - (block_cols - 1);
                const size_t last = min_size(diag, block_rows - 1);

                #pragma omp for schedule(static) reduction(max: max_delta)
                for (size_t row = first; row <= last; ++row) {
                    const size_t col = diag - row;
                    const size_t row_start = 1 + row * cfg->block_rows;
                    const size_t col_start = 1 + col * cfg->block_cols;
                    const size_t row_end = row_start + min_size(cfg->block_rows,
                                                                end - row_start);
                    const size_t col_end = col_start + min_size(cfg->block_cols,
                                                                end - col_start);
                    const double delta = sweep_block(grid, row_start, row_end,
                                                     col_start, col_end);
                    if (delta > max_delta) {
                        max_delta = delta;
                    }
                }
            }

            #pragma omp single
            {
                ++result.iterations;
                result.max_delta = max_delta;
                result.converged = max_delta <= cfg->eps;
                done = result.converged || result.iterations == cfg->max_iterations;
                max_delta = 0.0;
            }
        } while (!done);
    }
    return result;
}
