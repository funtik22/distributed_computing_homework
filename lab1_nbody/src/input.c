#include "input.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>

static const size_t MIN_BODIES = 1;
static const size_t MAX_BODIES = 100000;

bool read_bodies(const char *path, Bodies *bodies)
{
    FILE *const file = fopen(path, "r");
    if (file == NULL) {
        fprintf(stderr, "fopen(%s): %s\n", path, strerror(errno));
        return false;
    }
    size_t n = 0;
    if (fscanf(file, "%zu", &n) != 1 || n < MIN_BODIES || n > MAX_BODIES) {
        fprintf(stderr, "read_bodies(%s): bad body count (must be %zu..%zu)\n",
                path, MIN_BODIES, MAX_BODIES);
        fclose(file);
        return false;
    }
    if (!bodies_alloc(bodies, n)) {
        fprintf(stderr, "read_bodies(%s): out of memory for %zu bodies\n", path, n);
        fclose(file);
        return false;
    }
    for (size_t i = 0; i < n; ++i) {
        const int got = fscanf(file, "%lf %lf %lf %lf %lf %lf %lf",
                               &bodies->mass[i],
                               &bodies->pos[i].x, &bodies->pos[i].y, &bodies->pos[i].z,
                               &bodies->vel[i].x, &bodies->vel[i].y, &bodies->vel[i].z);
        if (got != 7) {
            fprintf(stderr, "read_bodies(%s): bad data on body %zu\n", path, i + 1);
            bodies_free(bodies);
            fclose(file);
            return false;
        }
        if (bodies->mass[i] <= 0.0) {
            fprintf(stderr, "read_bodies(%s): body %zu has non-positive mass\n", path, i + 1);
            bodies_free(bodies);
            fclose(file);
            return false;
        }
    }
    fclose(file);
    return true;
}
