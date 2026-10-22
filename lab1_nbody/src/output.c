#include "output.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>

bool output_open(Output *output, const char *path, size_t n)
{
    output->file = fopen(path, "w");
    if (output->file == NULL) {
        fprintf(stderr, "fopen(%s): %s\n", path, strerror(errno));
        return false;
    }
    if (fputs("t", output->file) == EOF) {
        fprintf(stderr, "write(%s): %s\n", path, strerror(errno));
        return false;
    }
    for (size_t i = 0; i < n; ++i) {
        if (fprintf(output->file, ",x%zu,y%zu,z%zu", i + 1, i + 1, i + 1) < 0) {
            fprintf(stderr, "write(%s): %s\n", path, strerror(errno));
            return false;
        }
    }
    if (fputc('\n', output->file) == EOF) {
        fprintf(stderr, "write(%s): %s\n", path, strerror(errno));
        return false;
    }
    return true;
}

bool output_write_row(Output *output, double t, const Vec3 *pos, size_t n)
{
    if (fprintf(output->file, "%.17g", t) < 0) {
        return false;
    }
    for (size_t i = 0; i < n; ++i) {
        if (fprintf(output->file, ",%.17g,%.17g,%.17g", pos[i].x, pos[i].y, pos[i].z) < 0) {
            return false;
        }
    }
    if (fputc('\n', output->file) == EOF) {
        return false;
    }
    return true;
}

bool output_close(Output *output)
{
    if (output->file == NULL) {
        return true;
    }
    const bool ok = fclose(output->file) != EOF;
    if (!ok) {
        fprintf(stderr, "fclose(trajectories): %s\n", strerror(errno));
    }
    output->file = NULL;
    return ok;
}
