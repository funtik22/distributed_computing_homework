#include <ctype.h>
#include <errno.h>
#include <inttypes.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cli.h"

#define MAX_THREADS 1024

static bool parse_uint(const char *text, uint64_t max, uint64_t *out)
{
    if (!isdigit((unsigned char)text[0])) {
        return false;
    }

    char *end;
    errno = 0;
    const uintmax_t value = strtoumax(text, &end, 10);
    if (errno == ERANGE || *end != '\0' || value == 0 || value > max) {
        return false;
    }

    *out = (uint64_t)value;
    return true;
}

static bool parse_real(const char *text, double *out)
{
    char *end;
    errno = 0;
    const double value = strtod(text, &end);
    if (end == text || *end != '\0' || errno == ERANGE || !isfinite(value)) {
        return false;
    }

    *out = value;
    return true;
}

bool cli_parse(int argc, char *const argv[], Config *cfg)
{
    uint64_t nthreads;
    Option *opt = &cfg->option;
    if ((argc != 10 && argc != 11)
        || !parse_real(argv[1], &opt->s0) || opt->s0 <= 0.0
        || !parse_real(argv[2], &opt->strike) || opt->strike <= 0.0
        || !parse_real(argv[3], &opt->maturity) || opt->maturity <= 0.0
        || !parse_real(argv[4], &opt->rate)
        || !parse_real(argv[5], &opt->sigma) || opt->sigma <= 0.0
        || !parse_uint(argv[7], SAMPLE_LIMIT, &cfg->npoints)
        || !parse_uint(argv[9], MAX_THREADS, &nthreads)) {
        return false;
    }

    if (strcmp(argv[6], "mcg59") == 0) {
        cfg->generator = GENERATOR_MCG59;
    } else if (strcmp(argv[6], "sobol") == 0) {
        cfg->generator = GENERATOR_SOBOL;
    } else {
        return false;
    }

    cfg->seed = 1;
    if (argc == 11 && (cfg->generator != GENERATOR_MCG59
        || !parse_uint(argv[10], MCG59_MASK, &cfg->seed) || cfg->seed % 2 == 0)) {
        return false;
    }

    cfg->parallel = strcmp(argv[8], "omp") == 0;
    cfg->nthreads = (int)nthreads;
    return cfg->parallel || (strcmp(argv[8], "seq") == 0 && nthreads == 1);
}

void cli_print_usage(const char *prog_name)
{
    fprintf(stderr,
            "usage: %s S0 K T r sigma {mcg59|sobol} N {seq|omp} threads [seed]\n"
            "  S0, K, T, sigma > 0; r is finite; N is in [1, %" PRIu64 "]\n"
            "  threads: 1 for seq, 1..%d for omp\n"
            "  seed: odd MCG59 state in [1, %" PRIu64 "], defaults to 1\n",
            prog_name, SAMPLE_LIMIT, MAX_THREADS, MCG59_MASK);
}
