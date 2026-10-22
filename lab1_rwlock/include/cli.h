#ifndef CLI_H
#define CLI_H

#include <stdbool.h>
#include <stddef.h>

#include "rw_lock.h"

typedef struct {
    RwLockKind kind;
    unsigned nthreads;
    size_t initial_keys;
    size_t total_ops;
    double search_frac;
    double insert_frac;
} Config;

bool cli_parse(int argc, char *const argv[], Config *cfg);

void cli_print_usage(const char *prog_name);

#endif
