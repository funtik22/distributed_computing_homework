#include <omp.h>
#include <stdio.h>
#include <stdlib.h>

#include "output.h"

int main(int argc, char *argv[])
{
    Config cfg;
    if (!cli_parse(argc, argv, &cfg)) {
        cli_print_usage(argv[0]);
        return EXIT_FAILURE;
    }

    Grid grid;
    if (!grid_init(&grid, cfg.n)) {
        fprintf(stderr, "Cannot allocate a %zu x %zu grid\n", cfg.n, cfg.n);
        return EXIT_FAILURE;
    }

    const double start = omp_get_wtime();
    const SolveResult result = cfg.parallel ? solve_parallel(&grid, &cfg)
                                            : solve_sequential(&grid, &cfg);
    const double elapsed = omp_get_wtime() - start;

    print_result(&cfg, &result, elapsed);
    const bool written = cfg.grid_path == NULL || grid_write_csv(cfg.grid_path, &grid);
    grid_free(&grid);
    return written ? EXIT_SUCCESS : EXIT_FAILURE;
}
