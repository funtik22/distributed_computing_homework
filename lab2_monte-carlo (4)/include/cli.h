#ifndef LAB2_OPTION_CLI_H
#define LAB2_OPTION_CLI_H

#include <stdbool.h>

#include "option.h"

typedef struct {
    Option option;
    GeneratorKind generator;
    uint64_t npoints;
    uint64_t seed;
    int nthreads;
    bool parallel;
} Config;

bool cli_parse(int argc, char *const argv[], Config *cfg);
void cli_print_usage(const char *prog_name);

#endif
