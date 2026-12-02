#ifndef HONG_IO_H
#define HONG_IO_H

#include "hull.h"

struct point *read_points(uint32_t *count);
int write_hull(const struct point *points, const struct links *ring);

#endif
