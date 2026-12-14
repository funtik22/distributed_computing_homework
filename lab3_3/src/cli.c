#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cli.h"

static bool parse_size(const char *text, int *value)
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

    *value = (int)parsed;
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
    if (argc != 5 || (strcmp(argv[1], "seq") != 0 && strcmp(argv[1], "mpi") != 0)) {
        return false;
    }

    cfg->parallel = strcmp(argv[1], "mpi") == 0;
    return parse_size(argv[2], &cfg->n) && cfg->n >= 3 &&
           parse_eps(argv[3], &cfg->eps) && parse_size(argv[4], &cfg->max_iterations);
}

void cli_print_usage(const char *program)
{
    fprintf(stderr, "Usage: %s seq|mpi N EPS MAX_ITER\n", program);
}
