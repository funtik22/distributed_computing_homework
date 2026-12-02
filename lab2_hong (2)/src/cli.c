#include "cli.h"

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>

int parse_thread_count(int argc, char **argv, int *threads)
{
    if (argc == 2) {
        char *end;
        errno = 0;
        long value = strtol(argv[1], &end, 10);
        if (errno == 0 && end != argv[1] && *end == '\0' &&
            value >= 1 && value <= INT_MAX) {
            *threads = (int)value;
            return 1;
        }
    }

    fprintf(stderr, "Usage: %s THREADS (1 for sequential recursion)\n", argv[0]);
    return 0;
}
