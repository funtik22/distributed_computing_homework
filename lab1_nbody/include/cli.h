#ifndef CLI_H
#define CLI_H

#include <stdbool.h>

typedef struct {
    unsigned nthreads;
    double t_end;
    const char *input_file;
    double dt;
} Config;

bool cli_parse(int argc, char *const argv[], Config *cfg);

void cli_print_usage(const char *prog_name);

#endif
