#include "csv_writer.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>

static const char CSV_HEADER[] = "x,y\n";

static bool write_rows(FILE *file, const PointBuffer *points)
{
    if (fputs(CSV_HEADER, file) == EOF) {
        return false;
    }
    for (size_t i = 0; i < points->size; ++i) {
        if (fprintf(file, "%.17g,%.17g\n", points->data[i].x, points->data[i].y) < 0) {
            return false;
        }
    }
    return true;
}

bool csv_write_points(const char *path, const PointBuffer *points)
{
    FILE *const file = fopen(path, "w");
    if (file == NULL) {
        fprintf(stderr, "fopen(%s): %s\n", path, strerror(errno));
        return false;
    }
    const bool written = write_rows(file, points);
    if (!written) {
        fprintf(stderr, "write(%s): %s\n", path, strerror(errno));
    }
    if (fclose(file) == EOF) {
        fprintf(stderr, "fclose(%s): %s\n", path, strerror(errno));
        return false;
    }
    return written;
}
