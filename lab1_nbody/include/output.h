#ifndef OUTPUT_H
#define OUTPUT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

#include "vec3.h"

typedef struct {
    FILE *file;
} Output;

bool output_open(Output *output, const char *path, size_t n);

bool output_write_row(Output *output, double t, const Vec3 *pos, size_t n);

bool output_close(Output *output);

#endif
