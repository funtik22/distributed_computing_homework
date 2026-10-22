#include "cli.h"

#include <ctype.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { EXPECTED_ARGC = 3 };

static const uint64_t MIN_THREADS = 1;
static const uint64_t MAX_THREADS = 1024;
static const uint64_t MIN_POINTS = 1;
static const uint64_t MAX_POINTS = 1000000000;
static const int DECIMAL_BASE = 10;

static bool parse_uint(const char *text, uint64_t min, uint64_t max, uint64_t *out)
{
    if (text == NULL || !isdigit((unsigned char)text[0])) {
        return false;
    }
    char *end = NULL;
    errno = 0;
    const unsigned long long value = strtoull(text, &end, DECIMAL_BASE);
    if (errno == ERANGE || *end != '\0') {
        return false;
    }
    if (value < min || value > max) {
        return false;
    }
    *out = (uint64_t)value;
    return true;
}

bool cli_parse(int argc, char *const argv[], Config *cfg)
{
    if (argc != EXPECTED_ARGC) {
        return false;
    }
    uint64_t nthreads = 0;
    uint64_t npoints = 0;
    if (!parse_uint(argv[1], MIN_THREADS, MAX_THREADS, &nthreads)
        || !parse_uint(argv[2], MIN_POINTS, MAX_POINTS, &npoints)) {
        return false;
    }
    cfg->nthreads = (unsigned)nthreads;
    cfg->npoints = (size_t)npoints;
    return true;
}

void cli_print_usage(const char *prog_name)
{
    fprintf(stderr,
            "usage: %s nthreads npoints\n"
            "  nthreads  number of threads, %llu..%llu\n"
            "  npoints   number of Mandelbrot set points to find, %llu..%llu\n",
            prog_name,
            (unsigned long long)MIN_THREADS, (unsigned long long)MAX_THREADS,
            (unsigned long long)MIN_POINTS, (unsigned long long)MAX_POINTS);
}
