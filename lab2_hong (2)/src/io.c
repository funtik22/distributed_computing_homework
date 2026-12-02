#include "io.h"

#include <inttypes.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

struct point *read_points(uint32_t *count)
{
    uintmax_t input_count;
    if (scanf("%" SCNuMAX, &input_count) != 1 || input_count == 0 ||
        input_count > MAX_POINTS || input_count > SIZE_MAX / sizeof(struct point)) {
        fprintf(stderr, "Expected a point count between 1 and %u\n", MAX_POINTS);
        return NULL;
    }

    struct point *points = malloc((size_t)input_count * sizeof(*points));
    if (points == NULL) {
        fprintf(stderr, "Cannot allocate the point array\n");
        return NULL;
    }

    *count = (uint32_t)input_count;
    for (uint32_t i = 0; i < *count; ++i) {
        if (scanf("%lf %lf", &points[i].x, &points[i].y) != 2 ||
            !isfinite(points[i].x) || !isfinite(points[i].y)) {
            fprintf(stderr, "Invalid coordinates at point %" PRIu32 "\n", i + 1);
            free(points);
            return NULL;
        }
    }
    return points;
}

int write_hull(const struct point *points, const struct links *ring)
{
    uint32_t count = 0;
    uint32_t i = 0;
    do {
        ++count;
        i = ring[i].next;
    } while (i != 0);

    if (printf("%" PRIu32 "\n", count) < 0) {
        return 0;
    }
    do {
        if (printf("%.17g %.17g\n", points[i].x, points[i].y) < 0) {
            return 0;
        }
        i = ring[i].next;
    } while (i != 0);
    return fflush(stdout) == 0;
}
