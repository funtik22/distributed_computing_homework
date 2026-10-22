#include "benchmark.h"

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { CACHE_LINE_SIZE = 64 };

static const unsigned SEED_BASE = 12345;

typedef struct {
    _Alignas(CACHE_LINE_SIZE) unsigned rank;
    size_t ops;
    unsigned seed;
    SortedList *list;
    RwLock *lock;
    const BenchmarkParams *params;
    BenchmarkStats stats;
} WorkerTask;

static void *benchmark_worker(void *arg)
{
    WorkerTask *const task = arg;
    const BenchmarkParams *const params = task->params;
    const double search_until = params->search_frac;
    const double insert_until = params->search_frac + params->insert_frac;
    for (size_t i = 0; i < task->ops; ++i) {
        const double x = (double)rand_r(&task->seed) / ((double)RAND_MAX + 1.0);
        const int key = (int)(rand_r(&task->seed) % (unsigned)params->key_range);
        if (x < search_until) {
            task->stats.search_ops++;
            rw_lock_rdlock(task->lock);
            sorted_list_contains(task->list, key);
            rw_lock_unlock(task->lock);
        } else if (x < insert_until) {
            task->stats.insert_ops++;
            rw_lock_wrlock(task->lock);
            const bool changed = sorted_list_insert(task->list, key);
            rw_lock_unlock(task->lock);
            if (changed) {
                task->stats.inserted++;
            }
        } else {
            task->stats.delete_ops++;
            rw_lock_wrlock(task->lock);
            const bool changed = sorted_list_remove(task->list, key);
            rw_lock_unlock(task->lock);
            if (changed) {
                task->stats.deleted++;
            }
        }
    }
    return NULL;
}

static unsigned start_threads(pthread_t *threads, WorkerTask *tasks, unsigned nthreads)
{
    for (unsigned r = 0; r < nthreads; ++r) {
        const int rc = pthread_create(&threads[r], NULL, benchmark_worker, &tasks[r]);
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

bool benchmark_fill(SortedList *list, size_t initial_keys, int key_range)
{
    for (size_t i = 0; i < initial_keys; ++i) {
        const int key = (int)((long long)i * key_range / (long long)initial_keys);
        sorted_list_insert(list, key);
    }
    return true;
}

bool benchmark_run(SortedList *list, RwLock *lock, const BenchmarkParams *params, BenchmarkStats *stats)
{
    const unsigned nthreads = params->nthreads;
    WorkerTask *const tasks = aligned_alloc(CACHE_LINE_SIZE, (size_t)nthreads * sizeof(WorkerTask));
    pthread_t *const threads = malloc((size_t)nthreads * sizeof(pthread_t));
    if (nthreads == 0 || tasks == NULL || threads == NULL) {
        fprintf(stderr, "benchmark_run: bad thread count or out of memory\n");
        free(tasks);
        free(threads);
        return false;
    }
    for (unsigned r = 0; r < nthreads; ++r) {
        const size_t ops = params->total_ops / nthreads + (r < params->total_ops % nthreads ? 1 : 0);
        tasks[r] = (WorkerTask){
            .rank = r,
            .ops = ops,
            .seed = SEED_BASE + r,
            .list = list,
            .lock = lock,
            .params = params,
            .stats = (BenchmarkStats){ 0 },
        };
    }
    const unsigned created = start_threads(threads, tasks, nthreads);
    const bool joined = join_threads(threads, created);
    *stats = (BenchmarkStats){ 0 };
    for (unsigned r = 0; r < created; ++r) {
        stats->search_ops += tasks[r].stats.search_ops;
        stats->insert_ops += tasks[r].stats.insert_ops;
        stats->delete_ops += tasks[r].stats.delete_ops;
        stats->inserted += tasks[r].stats.inserted;
        stats->deleted += tasks[r].stats.deleted;
    }
    const bool ok = (created == nthreads) && joined;
    free(tasks);
    free(threads);
    return ok;
}
