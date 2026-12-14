#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cli.h"

static const char *const mode_names[] = {
    [MODE_SEQ] = "seq",
    [MODE_ROWS] = "rows",
    [MODE_COLS] = "cols",
    [MODE_BLOCKS] = "blocks"
};

static bool parse_size(const char *text, int *value)
{
    if (*text < '0' || *text > '9') {
        return false;
    }

    char *end;
    errno = 0;
    const unsigned long parsed = strtoul(text, &end, 10);
    if (errno != 0 || *end != '\0' || parsed == 0 || parsed > INT_MAX) {
        return false;
    }

    *value = (int)parsed;
    return true;
}

bool cli_parse(int argc, char *argv[], Config *cfg)
{
    if (argc != 4 || !parse_size(argv[2], &cfg->m) ||
        !parse_size(argv[3], &cfg->n) || cfg->m > INT_MAX / cfg->n) {
        return false;
    }

    for (Mode mode = MODE_SEQ; mode <= MODE_BLOCKS; ++mode) {
        if (strcmp(argv[1], mode_name(mode)) == 0) {
            cfg->mode = mode;
            return true;
        }
    }
    return false;
}

void cli_print_usage(const char *program)
{
    fprintf(stderr, "Usage: %s seq M N\n"
                    "       mpirun -np P %s rows|cols|blocks M N\n"
                    "M and N must be positive, with M * N <= %d.\n",
            program, program, INT_MAX);
}

const char *mode_name(Mode mode)
{
    return mode_names[mode];
}
