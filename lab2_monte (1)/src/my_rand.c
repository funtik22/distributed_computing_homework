#include <stdint.h>

#include "my_rand.h"

static const uint64_t MULTIPLIER = UINT64_C(279470273);
static const uint64_t MODULUS = UINT64_C(4294967291);

unsigned my_rand(unsigned *state)
{
    *state = (unsigned)(((uint64_t)*state * MULTIPLIER) % MODULUS);
    return *state;
}

double my_drand(unsigned *state)
{
    return (double)my_rand(state) / (double)MODULUS;
}
