#include "cli.h"
#include "io.h"

#include <omp.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv)
{
    int requested_threads;
    if (!parse_thread_count(argc, argv, &requested_threads)) {
        return EXIT_FAILURE;
    }

    uint32_t count;
    struct point *points = read_points(&count);
    if (points == NULL) {
        return EXIT_FAILURE;
    }

    omp_set_dynamic(0);
    double start = omp_get_wtime();
    qsort(points, count, sizeof(*points), point_compare);
    double sorted = omp_get_wtime();

    struct links *ring = malloc((size_t)count * sizeof(*ring));
    if (ring == NULL) {
        fprintf(stderr, "Cannot allocate the hull links\n");
        free(points);
        return EXIT_FAILURE;
    }

    int actual_threads;
    hull_build(points, ring, count, requested_threads, &actual_threads);
    double end = omp_get_wtime();
    fprintf(stderr, "threads=%d time=%.9f sort=%.9f hull=%.9f\n",
            actual_threads, end - start, sorted - start, end - sorted);

    int success = write_hull(points, ring);
    if (!success) {
        fprintf(stderr, "Cannot write the hull\n");
    }
    free(ring);
    free(points);
    return success ? EXIT_SUCCESS : EXIT_FAILURE;
}
