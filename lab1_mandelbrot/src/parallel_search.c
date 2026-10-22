#include "parallel_search.h"

#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "mandelbrot.h"
#include "sampler.h"

enum { CACHE_LINE_SIZE = 64 };

static const uint64_t SCAN_LIMIT_FACTOR = 100;
static const uint64_t SCAN_LIMIT_SLACK = 10000;

typedef struct {
    _Alignas(CACHE_LINE_SIZE) unsigned rank;
    unsigned nthreads;
    size_t quota;
    PointBuffer points;
    bool ok;
} WorkerTask;

static void *search_worker(void *arg)
{
    WorkerTask *const task = arg;
    if (!point_buffer_init(&task->points, task->quota)) {
        fprintf(stderr, "rank %u: out of memory\n", task->rank);
        return NULL;
    }
    const uint64_t limit = (uint64_t)task->quota * SCAN_LIMIT_FACTOR + SCAN_LIMIT_SLACK;
    uint64_t scanned = 0;
    for (uint64_t k = task->rank; task->points.size < task->quota; k += task->nthreads) {
        if (++scanned > limit) {
            fprintf(stderr, "rank %u: scan limit of %llu candidates exceeded\n",
                    task->rank, (unsigned long long)limit);
            return NULL;
        }
        const Point c = sampler_candidate(k);
        if (mandelbrot_contains(c.x, c.y)) {
            task->points.data[task->points.size++] = c;
        }
    }
    task->ok = true;
    return NULL;
}

static unsigned start_threads(pthread_t *threads, WorkerTask *tasks, unsigned nthreads)
{
    for (unsigned r = 0; r < nthreads; ++r) {
        const int rc = pthread_create(&threads[r], NULL, search_worker, &tasks[r]);
        if (rc != 0) {
            fprintf(stderr, "pthread_create(rank=%u): %s\n", r, strerror(rc));
            return r;
        }
    }
    return nthreads;
}

static bool join_threads(pthread_t *threads, unsigned count)
{
    bool ok = true;
    for (unsigned r = 0; r < count; ++r) {
        const int rc = pthread_join(threads[r], NULL);
        if (rc != 0) {
            fprintf(stderr, "pthread_join(rank=%u): %s\n", r, strerror(rc));
            ok = false;
        }
    }
    return ok;
}

static bool collect_results(WorkerTask *tasks, unsigned nthreads, size_t npoints, PointBuffer *out)
{
    bool ok = point_buffer_init(out, npoints);
    for (unsigned r = 0; r < nthreads; ++r) {
        ok = ok && tasks[r].ok && point_buffer_append(out, &tasks[r].points);
        point_buffer_free(&tasks[r].points);
    }
    if (!ok) {
        point_buffer_free(out);
    }
    return ok;
}

bool parallel_search(size_t npoints, unsigned nthreads, PointBuffer *out)
{
    point_buffer_init(out, 0);
    WorkerTask *const tasks = aligned_alloc(CACHE_LINE_SIZE, (size_t)nthreads * sizeof(WorkerTask));
    pthread_t *const threads = malloc((size_t)nthreads * sizeof(pthread_t));
    if (nthreads == 0 || tasks == NULL || threads == NULL) {
        fprintf(stderr, "parallel_search: bad thread count or out of memory\n");
        free(tasks);
        free(threads);
        return false;
    }
    for (unsigned r = 0; r < nthreads; ++r) {
        const size_t quota = npoints / nthreads + (r < npoints % nthreads ? 1 : 0);
        tasks[r] = (WorkerTask){ .rank = r, .nthreads = nthreads, .quota = quota, .ok = false };
    }
    const unsigned created = start_threads(threads, tasks, nthreads);
    const bool joined = join_threads(threads, created);
    bool ok = collect_results(tasks, nthreads, npoints, out);
    if (ok && (created != nthreads || !joined)) {
        point_buffer_free(out);
        ok = false;
    }
    free(tasks);
    free(threads);
    return ok;
}
