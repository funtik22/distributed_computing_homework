#include "hull.h"

#include <omp.h>
#include <stdbool.h>

struct tangent {
    uint32_t left;
    uint32_t right;
};

static void connect(struct links *ring, uint32_t from, uint32_t to)
{
    ring[from].next = to;
    ring[to].prev = from;
}

static struct tangent find_tangent(const struct point *points,
                                   const struct links *ring, uint32_t mid,
                                   bool upper)
{
    struct tangent line = {mid - 1, mid};

    for (;;) {
        uint32_t neighbor = upper ? ring[line.left].next : ring[line.left].prev;
        if (neighbor != line.left) {
            int side = point_orientation(points[line.left], points[line.right],
                                         points[neighbor]);
            if ((upper ? side > 0 : side < 0) ||
                (side == 0 && neighbor < line.left)) {
                line.left = neighbor;
                continue;
            }
        }

        neighbor = upper ? ring[line.right].prev : ring[line.right].next;
        if (neighbor != line.right) {
            int side = point_orientation(points[line.left], points[line.right],
                                         points[neighbor]);
            if ((upper ? side > 0 : side < 0) ||
                (side == 0 && neighbor > line.right)) {
                line.right = neighbor;
                continue;
            }
        }
        return line;
    }
}

static void build_range(const struct point *points, struct links *ring,
                        uint32_t begin, uint32_t end, bool tasks)
{
    uint32_t count = end - begin;
    if (count <= 2) {
        connect(ring, begin, end - 1);
        connect(ring, end - 1, begin);
        return;
    }

    uint32_t mid = begin + count / 2;
    if (tasks && count >= 2 * TASK_THRESHOLD) {
        #pragma omp task default(none) firstprivate(points, ring, begin, mid)
        build_range(points, ring, begin, mid, true);
        #pragma omp task default(none) firstprivate(points, ring, mid, end)
        build_range(points, ring, mid, end, true);
        #pragma omp taskwait
    } else {
        build_range(points, ring, begin, mid, false);
        build_range(points, ring, mid, end, false);
    }

    struct tangent upper = find_tangent(points, ring, mid, true);
    struct tangent lower = find_tangent(points, ring, mid, false);
    connect(ring, upper.right, upper.left);
    connect(ring, lower.left, lower.right);
}

void hull_build(const struct point *points, struct links *ring, uint32_t count,
                int requested_threads, int *actual_threads)
{
    if (requested_threads == 1) {
        *actual_threads = 1;
        build_range(points, ring, 0, count, false);
        return;
    }

    #pragma omp parallel default(none) num_threads(requested_threads) \
        shared(points, ring, count, actual_threads)
    {
        #pragma omp single
        {
            *actual_threads = omp_get_num_threads();
            build_range(points, ring, 0, count, *actual_threads > 1);
        }
    }
}
