#ifndef MATMUL_CLI_H
#define MATMUL_CLI_H

struct options {
    int n;
    int grid_side;
};

struct options parse_options(int argc, char **argv, int processes);

#endif
