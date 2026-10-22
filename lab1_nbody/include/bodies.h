#ifndef BODIES_H
#define BODIES_H

#include <stdbool.h>
#include <stddef.h>

#include "vec3.h"

typedef struct {
    size_t n;
    double *mass;
    Vec3 *pos;
    Vec3 *vel;
} Bodies;

bool bodies_alloc(Bodies *bodies, size_t n);

void bodies_free(Bodies *bodies);

#endif
