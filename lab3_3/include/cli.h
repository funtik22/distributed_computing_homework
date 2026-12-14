#ifndef DIRICHLET_CLI_H
#define DIRICHLET_CLI_H

#include <stdbool.h>

typedef struct {
    bool parallel;
    int n;
    double eps;
    int max_iterations;
} Config;

bool cli_parse(int argc, char *argv[], Config *cfg);
void cli_print_usage(const char *program);

#endif
