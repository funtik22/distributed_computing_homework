#include <ctype.h>
#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>

#include "cli.h"

static const uint64_t MAX_THREADS = 1024;
static const uint64_t MAX_POINTS = 1000000000;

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

bool cli_parse(int argc, char *const argv[], Config *cfg)
{
    uint64_t nthreads;
    uint64_t npoints;
    if (argc != 3 || !parse_uint(argv[1], MAX_THREADS, &nthreads)
        || !parse_uint(argv[2], MAX_POINTS, &npoints)) {
        return false;
    }

    cfg->nthreads = (int)nthreads;
    cfg->npoints = npoints;
    return true;
}

void cli_print_usage(const char *prog_name)
{
    fprintf(stderr,
            "usage: %s nthreads npoints\n"
            "  nthreads  number of threads, 1..%" PRIu64 "\n"
            "  npoints   number of random points, 1..%" PRIu64 "\n",
            prog_name, MAX_THREADS, MAX_POINTS);
}
