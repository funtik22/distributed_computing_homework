#include "bodies.h"

#include <stdlib.h>

bool bodies_alloc(Bodies *bodies, size_t n)
{
    bodies->n = n;
    bodies->mass = malloc(n * sizeof(double));
    bodies->pos = malloc(n * sizeof(Vec3));
    bodies->vel = malloc(n * sizeof(Vec3));
    if (bodies->mass == NULL || bodies->pos == NULL || bodies->vel == NULL) {
        bodies_free(bodies);
        return false;
    }
    return true;
}

void bodies_free(Bodies *bodies)
{
    free(bodies->mass);
    free(bodies->pos);
    free(bodies->vel);
    bodies->mass = NULL;
    bodies->pos = NULL;
    bodies->vel = NULL;
    bodies->n = 0;
}
