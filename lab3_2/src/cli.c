#include "cli.h"

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int parse_size(const char *text)
{
    char *end;
    errno = 0;
    long value = strtol(text, &end, 10);
    if (errno != 0 || end == text || *end != '\0' ||
        value <= 0 || value > INT_MAX) {
        return 0;
    }
    return (int)value;
}

static int square_grid_side(int processes)
{
    int side = 1;
    while (side < processes / side) {
        ++side;
    }
    if (processes / side != side || processes % side != 0) {
        return 0;
    }
    return side;
}

struct options parse_options(int argc, char **argv, int processes)
{
    const struct options invalid = {0, 0};

    if (argc != 3 || (strcmp(argv[1], "seq") != 0 &&
                      strcmp(argv[1], "cannon") != 0)) {
        fprintf(stderr, "Использование: %s seq N или mpirun -np p %s cannon N\n",
                argv[0], argv[0]);
        return invalid;
    }

    int n = parse_size(argv[2]);
    if (n == 0) {
        fprintf(stderr, "N должно быть целым числом от 1 до %d.\n", INT_MAX);
        return invalid;
    }

    if (strcmp(argv[1], "seq") == 0) {
        if (processes != 1) {
            fprintf(stderr, "Режим seq требует одного процесса.\n");
            return invalid;
        }
        return (struct options){n, 0};
    }

    int side = square_grid_side(processes);
    if (side == 0) {
        fprintf(stderr, "Число процессов p=%d должно быть полным квадратом.\n",
                processes);
        return invalid;
    }
    if (n % side != 0) {
        fprintf(stderr, "N=%d должно быть кратно стороне сетки q=%d.\n", n, side);
        return invalid;
    }
    return (struct options){n, side};
}
