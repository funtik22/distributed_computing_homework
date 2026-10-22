#include "cli.h"

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

enum { MIN_ARGC = 4, MAX_ARGC = 5 };

static const unsigned long MIN_THREADS = 1;
static const unsigned long MAX_THREADS = 1024;
static const double DEFAULT_DT = 0.01;
static const int DECIMAL_BASE = 10;

static bool parse_threads(const char *text, unsigned *out)
{
    if (text == NULL || !isdigit((unsigned char)text[0])) {
        return false;
    }
    char *end = NULL;
    errno = 0;
    const unsigned long value = strtoul(text, &end, DECIMAL_BASE);
    if (errno == ERANGE || *end != '\0' || value < MIN_THREADS || value > MAX_THREADS) {
        return false;
    }
    *out = (unsigned)value;
    return true;
}

static bool parse_positive_double(const char *text, double *out)
{
    char *end = NULL;
    errno = 0;
    const double value = strtod(text, &end);
    if (errno == ERANGE || end == text || *end != '\0' || !(value > 0.0)) {
        return false;
    }
    *out = value;
    return true;
}

bool cli_parse(int argc, char *const argv[], Config *cfg)
{
    if (argc != MIN_ARGC && argc != MAX_ARGC) {
        return false;
    }
    if (!parse_threads(argv[1], &cfg->nthreads)
        || !parse_positive_double(argv[2], &cfg->t_end)) {
        return false;
    }
    cfg->input_file = argv[3];
    cfg->dt = DEFAULT_DT;
    if (argc == MAX_ARGC && !parse_positive_double(argv[4], &cfg->dt)) {
        return false;
    }
    return true;
}

void cli_print_usage(const char *prog_name)
{
    fprintf(stderr,
            "usage: %s nthreads t_end input_file [dt]\n"
            "  nthreads    number of threads, %lu..%lu\n"
            "  t_end       final time, > 0\n"
            "  input_file  file with masses, start positions and velocities\n"
            "  dt          optional time step, > 0 (default %g)\n",
            prog_name, MIN_THREADS, MAX_THREADS, DEFAULT_DT);
}
