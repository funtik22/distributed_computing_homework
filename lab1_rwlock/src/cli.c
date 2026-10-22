#include "cli.h"

#include <ctype.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { EXPECTED_ARGC = 7 };

static const uint64_t MIN_THREADS = 1;
static const uint64_t MAX_THREADS = 1024;
static const uint64_t MAX_INITIAL_KEYS = 100000;
static const uint64_t MIN_OPS = 1;
static const uint64_t MAX_OPS = 1000000000;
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

static bool parse_frac(const char *text, double *out)
{
    if (text == NULL || text[0] == '\0') {
        return false;
    }
    char *end = NULL;
    errno = 0;
    const double value = strtod(text, &end);
    if (errno == ERANGE || *end != '\0') {
        return false;
    }
    if (value < 0.0 || value > 1.0) {
        return false;
    }
    *out = value;
    return true;
}

static bool parse_impl(const char *text, RwLockKind *out)
{
    if (text == NULL) {
        return false;
    }
    if (strcmp(text, "my") == 0) {
        *out = RW_LOCK_MY;
        return true;
    }
    if (strcmp(text, "pthread") == 0) {
        *out = RW_LOCK_PTHREAD;
        return true;
    }
    return false;
}

bool cli_parse(int argc, char *const argv[], Config *cfg)
{
    if (argc != EXPECTED_ARGC) {
        return false;
    }
    uint64_t nthreads = 0;
    uint64_t initial_keys = 0;
    uint64_t total_ops = 0;
    if (!parse_impl(argv[1], &cfg->kind)
        || !parse_uint(argv[2], MIN_THREADS, MAX_THREADS, &nthreads)
        || !parse_uint(argv[3], 0, MAX_INITIAL_KEYS, &initial_keys)
        || !parse_uint(argv[4], MIN_OPS, MAX_OPS, &total_ops)
        || !parse_frac(argv[5], &cfg->search_frac)
        || !parse_frac(argv[6], &cfg->insert_frac)) {
        return false;
    }
    if (cfg->search_frac + cfg->insert_frac > 1.0) {
        return false;
    }
    cfg->nthreads = (unsigned)nthreads;
    cfg->initial_keys = (size_t)initial_keys;
    cfg->total_ops = (size_t)total_ops;
    return true;
}

void cli_print_usage(const char *prog_name)
{
    fprintf(stderr,
            "usage: %s impl nthreads initial_keys total_ops search_frac insert_frac\n"
            "  impl          my or pthread\n"
            "  nthreads      number of threads, %llu..%llu\n"
            "  initial_keys  keys inserted before start, 0..%llu\n"
            "  total_ops     total operations over all threads, %llu..%llu\n"
            "  search_frac   fraction of searches, 0..1\n"
            "  insert_frac   fraction of inserts, 0..1 (search + insert <= 1)\n",
            prog_name,
            (unsigned long long)MIN_THREADS, (unsigned long long)MAX_THREADS,
            (unsigned long long)MAX_INITIAL_KEYS,
            (unsigned long long)MIN_OPS, (unsigned long long)MAX_OPS);
}
