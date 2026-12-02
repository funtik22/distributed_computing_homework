#ifndef LAB2_MONTE_CLI_H
#define LAB2_MONTE_CLI_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    int nthreads;
    uint64_t npoints;
} Config;

bool cli_parse(int argc, char *const argv[], Config *cfg);
void cli_print_usage(const char *prog_name);

#endif
