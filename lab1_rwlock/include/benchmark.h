#ifndef BENCHMARK_H
#define BENCHMARK_H

#include <stdbool.h>
#include <stddef.h>

#include "rw_lock.h"
#include "sorted_list.h"

typedef struct {
    unsigned nthreads;
    size_t total_ops;
    double search_frac;
    double insert_frac;
    int key_range;
} BenchmarkParams;

typedef struct {
    size_t search_ops;
    size_t insert_ops;
    size_t delete_ops;
    size_t inserted;
    size_t deleted;
} BenchmarkStats;

bool benchmark_fill(SortedList *list, size_t initial_keys, int key_range);

bool benchmark_run(SortedList *list, RwLock *lock, const BenchmarkParams *params, BenchmarkStats *stats);

#endif
