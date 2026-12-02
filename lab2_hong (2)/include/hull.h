#ifndef HONG_HULL_H
#define HONG_HULL_H

#include <stdint.h>

#include "point.h"

#define MAX_POINTS 100000000u
#define TASK_THRESHOLD 32768u

struct links {
    uint32_t next;
    uint32_t prev;
};

void hull_build(const struct point *points, struct links *ring, uint32_t count,
                int requested_threads, int *actual_threads);

#endif
