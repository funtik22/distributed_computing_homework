#include "generator.h"

#define MCG59_MULTIPLIER UINT64_C(302875106592253)

static uint64_t mcg59_multiply(uint64_t a, uint64_t b)
{
    return (a * b) & MCG59_MASK;
}

static uint64_t mcg59_at(uint64_t seed, uint64_t index)
{
    uint64_t factor = MCG59_MULTIPLIER;
    while (index != 0) {
        if (index & 1) {
            seed = mcg59_multiply(seed, factor);
        }
        factor = mcg59_multiply(factor, factor);
        index >>= 1;
    }
    return seed;
}

static uint64_t sobol_at(uint64_t index)
{
    uint64_t gray = index ^ (index >> 1);
    uint64_t direction = UINT64_C(1) << 63;
    uint64_t state = 0;
    while (gray != 0) {
        if (gray & 1) {
            state ^= direction;
        }
        gray >>= 1;
        direction >>= 1;
    }
    return state;
}

static uint64_t sobol_direction(uint64_t next_index)
{
    uint64_t direction = UINT64_C(1) << 63;
    while ((next_index & 1) == 0) {
        next_index >>= 1;
        direction >>= 1;
    }
    return direction;
}

Generator generator_at(GeneratorKind kind, uint64_t seed, uint64_t index)
{
    const uint64_t state = kind == GENERATOR_MCG59
        ? mcg59_at(seed, index) : sobol_at(index);
    return (Generator){kind, index, state};
}

double generator_next(Generator *generator)
{
    uint64_t top_bits;
    if (generator->kind == GENERATOR_MCG59) {
        top_bits = generator->state >> 7;
        generator->state = mcg59_multiply(generator->state, MCG59_MULTIPLIER);
    } else {
        top_bits = generator->state >> 12;
        generator->state ^= sobol_direction(++generator->index);
    }

    return ((double)top_bits + 0.5) * 0x1p-52;
}
