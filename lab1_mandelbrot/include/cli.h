#ifndef CLI_H
#define CLI_H

#include <stdbool.h>
#include <stddef.h>

typedef struct {
    unsigned nthreads;
    size_t npoints;
} Config;

bool cli_parse(int argc, char *const argv[], Config *cfg);

void cli_print_usage(const char *prog_name);

#endif
