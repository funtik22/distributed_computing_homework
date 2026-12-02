#ifndef DIRIHLE_CLI_H
#define DIRIHLE_CLI_H

#include <stdbool.h>
#include <stddef.h>

typedef struct {
    bool parallel;
    size_t n;
    size_t block_rows;
    size_t block_cols;
    int threads;
    double eps;
    size_t max_iterations;
    const char *grid_path;
} Config;

bool cli_parse(int argc, char *argv[], Config *cfg);
void cli_print_usage(const char *program);

#endif
