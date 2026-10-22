#include "simulation.h"

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "barrier.h"
#include "physics.h"
#include "timer.h"

typedef struct {
    Bodies *bodies;
    double dt;
    size_t nsteps;
    unsigned nthreads;
    Output *output;
    Barrier barrier;
    Vec3 **local_forces;
    bool write_failed;
    double io_time;
} Shared;

typedef struct {
    unsigned rank;
    Shared *shared;
} Worker;

static void write_row_timed(Shared *s, double t, double *io_time)
{
    if (s->write_failed) {
        return;
    }
    double start, end;
    GET_TIME(start);
    const bool ok = output_write_row(s->output, t, s->bodies->pos, s->bodies->n);
    GET_TIME(end);
    *io_time += end - start;
    if (!ok) {
        s->write_failed = true;
    }
}

static void *simulation_worker(void *arg)
{
    Worker *const worker = arg;
    Shared *const s = worker->shared;
    const unsigned rank = worker->rank;
    const unsigned p = s->nthreads;
    const size_t n = s->bodies->n;
    const double dt = s->dt;

    Vec3 *const local = malloc(n * sizeof(Vec3));
    s->local_forces[rank] = local;
    barrier_wait(&s->barrier);

    for (unsigned r = 0; r < p; ++r) {
        if (s->local_forces[r] == NULL) {
            return NULL;
        }
    }

    const size_t base = n / p;
    const size_t rem = n % p;
    const size_t first = rank * base + (rank < rem ? rank : rem);
    const size_t last = first + base + (rank < rem ? 1 : 0);

    double io_time = 0.0;
    if (rank == 0) {
        write_row_timed(s, 0.0, &io_time);
    }

    for (size_t step = 0; step < s->nsteps; ++step) {
        memset(local, 0, n * sizeof(Vec3));
        for (size_t q = rank; q < n; q += p) {
            for (size_t k = q + 1; k < n; ++k) {
                const Vec3 f = pair_force(s->bodies->mass[q], s->bodies->pos[q],
                                          s->bodies->mass[k], s->bodies->pos[k]);
                local[q] = vec3_add(local[q], f);
                local[k] = vec3_sub(local[k], f);
            }
        }
        barrier_wait(&s->barrier);

        for (size_t q = first; q < last; ++q) {
            Vec3 force = { 0.0, 0.0, 0.0 };
            for (unsigned r = 0; r < p; ++r) {
                force = vec3_add(force, s->local_forces[r][q]);
            }
            euler_step(&s->bodies->pos[q], &s->bodies->vel[q], force, s->bodies->mass[q], dt);
        }
        barrier_wait(&s->barrier);

        if (rank == 0) {
            write_row_timed(s, (double)(step + 1) * dt, &io_time);
        }
    }

    if (rank == 0) {
        s->io_time = io_time;
    }
    return NULL;
}

static void start_threads(pthread_t *threads, Worker *workers, unsigned nthreads)
{
    for (unsigned r = 0; r < nthreads; ++r) {
        const int rc = pthread_create(&threads[r], NULL, simulation_worker, &workers[r]);
        if (rc != 0) {
            fprintf(stderr, "pthread_create(rank=%u): %s\n", r, strerror(rc));
            exit(EXIT_FAILURE);
        }
    }
}

static void join_threads(pthread_t *threads, unsigned nthreads)
{
    for (unsigned r = 0; r < nthreads; ++r) {
        const int rc = pthread_join(threads[r], NULL);
        if (rc != 0) {
            fprintf(stderr, "pthread_join(rank=%u): %s\n", r, strerror(rc));
        }
    }
}

bool simulation_run(Bodies *bodies, unsigned nthreads, double dt, size_t nsteps,
                    Output *output, SimulationStats *stats)
{
    Shared shared = {
        .bodies = bodies,
        .dt = dt,
        .nsteps = nsteps,
        .nthreads = nthreads,
        .output = output,
        .local_forces = NULL,
        .write_failed = false,
        .io_time = 0.0,
    };
    if (!barrier_init(&shared.barrier, nthreads)) {
        return false;
    }
    shared.local_forces = calloc(nthreads, sizeof(Vec3 *));
    Worker *const workers = malloc(nthreads * sizeof(Worker));
    pthread_t *const threads = malloc(nthreads * sizeof(pthread_t));
    if (shared.local_forces == NULL || workers == NULL || threads == NULL) {
        fprintf(stderr, "simulation_run: out of memory\n");
        free(shared.local_forces);
        free(workers);
        free(threads);
        barrier_destroy(&shared.barrier);
        return false;
    }
    for (unsigned r = 0; r < nthreads; ++r) {
        workers[r].rank = r;
        workers[r].shared = &shared;
    }

    start_threads(threads, workers, nthreads);
    join_threads(threads, nthreads);

    bool ok = true;
    for (unsigned r = 0; r < nthreads; ++r) {
        if (shared.local_forces[r] == NULL) {
            ok = false;
        }
        free(shared.local_forces[r]);
    }
    if (!ok) {
        fprintf(stderr, "simulation_run: out of memory for per-thread forces\n");
    }
    if (shared.write_failed) {
        fprintf(stderr, "simulation_run: writing output failed\n");
        ok = false;
    }
    stats->io_time = shared.io_time;

    free(shared.local_forces);
    free(workers);
    free(threads);
    barrier_destroy(&shared.barrier);
    return ok;
}
