#include <stdbool.h>
#include <stdint.h>

#include <omp.h>

#include "monte_carlo.h"
#include "my_rand.h"

static const unsigned RNG_SEED = 1;

static double random_coordinate(unsigned *state)
{
    return 2.0 * my_drand(state) - 1.0;
}

static bool sample_hit(unsigned *state)
{
    const double x = random_coordinate(state);
    const double y = random_coordinate(state);
    return x * x + y * y <= 1.0;
}

uint64_t monte_carlo_seq(uint64_t npoints)
{
    unsigned state = RNG_SEED;
    uint64_t hits = 0;
    for (uint64_t i = 0; i < npoints; ++i) {
        hits += sample_hit(&state);
    }
    return hits;
}

uint64_t monte_carlo_parallel(uint64_t npoints, int nthreads, int *actual_threads)
{
    uint64_t hits = 0;

    #pragma omp parallel num_threads(nthreads) default(none) \
        shared(npoints, hits, actual_threads, RNG_SEED)
    {
        const int thread_id = omp_get_thread_num();
        unsigned state = RNG_SEED + (unsigned)thread_id;
        if (thread_id == 0) {
            *actual_threads = omp_get_num_threads();
        }

        #pragma omp for schedule(static) reduction(+:hits)
        for (uint64_t i = 0; i < npoints; ++i) {
            hits += sample_hit(&state);
        }
    }

    return hits;
}
