#ifndef MATVEC_CLI_H
#define MATVEC_CLI_H

#include <stdbool.h>

typedef enum {
    MODE_SEQ,
    MODE_ROWS,
    MODE_COLS,
    MODE_BLOCKS
} Mode;

typedef struct {
    Mode mode;
    int m;
    int n;
} Config;

bool cli_parse(int argc, char *argv[], Config *cfg);
void cli_print_usage(const char *program);
const char *mode_name(Mode mode);

#endif
