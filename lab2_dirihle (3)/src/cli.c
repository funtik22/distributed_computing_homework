#include <errno.h>
#include <math.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cli.h"

static bool parse_size(const char *text, size_t *value)
{
    char *end;
    if (*text < '0' || *text > '9') {
        return false;
    }

    errno = 0;
    const unsigned long parsed = strtoul(text, &end, 10);
    if (errno != 0 || *end != '\0' || parsed == 0 || parsed > INT_MAX) {
        return false;
    }

    *value = parsed;
    return true;
}

static bool parse_eps(const char *text, double *eps)
{
    char *end;
    errno = 0;
    *eps = strtod(text, &end);
    return errno == 0 && end != text && *end == '\0' && isfinite(*eps) && *eps > 0;
}

bool cli_parse(int argc, char *argv[], Config *cfg)
{
    if (argc != 8 && argc != 9) {
        return false;
    }
    if (strcmp(argv[1], "seq") != 0 && strcmp(argv[1], "omp") != 0) {
        return false;
    }

    size_t threads;
    if (!parse_size(argv[2], &cfg->n) || cfg->n < 3 ||
        !parse_size(argv[3], &cfg->block_rows) ||
        !parse_size(argv[4], &cfg->block_cols) ||
        !parse_size(argv[5], &threads) ||
        !parse_eps(argv[6], &cfg->eps) ||
        !parse_size(argv[7], &cfg->max_iterations)) {
        return false;
    }

    cfg->parallel = strcmp(argv[1], "omp") == 0;
    cfg->threads = (int)threads;
    cfg->grid_path = argc == 9 ? argv[8] : NULL;
    return true;
}

void cli_print_usage(const char *program)
{
    fprintf(stderr,
            "Usage: %s seq|omp N BLOCK_ROWS BLOCK_COLS THREADS EPS MAX_ITER [GRID.csv]\n",
            program);
}
