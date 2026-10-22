#ifndef CSV_WRITER_H
#define CSV_WRITER_H

#include <stdbool.h>

#include "point.h"

bool csv_write_points(const char *path, const PointBuffer *points);

#endif
