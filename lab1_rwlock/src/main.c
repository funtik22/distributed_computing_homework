#include <stdio.h>
#include <stdlib.h>

#include "benchmark.h"
#include "cli.h"
#include "rw_lock.h"
#include "sorted_list.h"
#include "timer.h"

enum { KEY_RANGE_SLACK = 1000 };

static const char *impl_name(RwLockKind kind)
{
    return kind == RW_LOCK_MY ? "my" : "pthread";
}

int main(int argc, char *argv[])
{
    Config cfg;
    if (!cli_parse(argc, argv, &cfg)) {
        cli_print_usage(argc > 0 ? argv[0] : "program");
        return EXIT_FAILURE;
    }

    const int key_range = (int)(2 * cfg.initial_keys + KEY_RANGE_SLACK);

    SortedList list;
    sorted_list_init(&list);

    RwLock lock;
    if (!rw_lock_init(&lock, cfg.kind)) {
        sorted_list_free(&list);
        return EXIT_FAILURE;
    }

    if (!benchmark_fill(&list, cfg.initial_keys, key_range)) {
        rw_lock_destroy(&lock);
        sorted_list_free(&list);
        return EXIT_FAILURE;
    }
    const size_t initial_size = list.size;

    const BenchmarkParams params = {
        .nthreads = cfg.nthreads,
        .total_ops = cfg.total_ops,
        .search_frac = cfg.search_frac,
        .insert_frac = cfg.insert_frac,
        .key_range = key_range,
    };
    BenchmarkStats stats;
    double start, end;
    GET_TIME(start);
    const bool ok = benchmark_run(&list, &lock, &params, &stats);
    GET_TIME(end);
    if (!ok) {
        rw_lock_destroy(&lock);
        sorted_list_free(&list);
        return EXIT_FAILURE;
    }

    const size_t expected_size = initial_size + stats.inserted - stats.deleted;
    const bool check = (list.size == expected_size) && sorted_list_is_valid(&list);
    const double delete_frac = 1.0 - cfg.search_frac - cfg.insert_frac;

    fprintf(stderr,
            "impl=%s threads=%u initial=%zu ops=%zu search=%g insert=%g delete=%g time=%.6f check=%s\n",
            impl_name(cfg.kind), cfg.nthreads, initial_size, cfg.total_ops,
            cfg.search_frac, cfg.insert_frac, delete_frac,
            end - start, check ? "ok" : "fail");

    sorted_list_free(&list);
    rw_lock_destroy(&lock);
    return check ? EXIT_SUCCESS : EXIT_FAILURE;
}
