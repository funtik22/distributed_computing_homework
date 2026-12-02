#ifndef LAB2_OPTION_GENERATOR_H
#define LAB2_OPTION_GENERATOR_H

#include <stdint.h>

#define MCG59_MASK ((UINT64_C(1) << 59) - 1)
#define SAMPLE_LIMIT (UINT64_C(1) << 52)

typedef enum {
    GENERATOR_MCG59,
    GENERATOR_SOBOL
} GeneratorKind;

typedef struct {
    GeneratorKind kind;
    uint64_t index;
    uint64_t state;
} Generator;

Generator generator_at(GeneratorKind kind, uint64_t seed, uint64_t index);
double generator_next(Generator *generator);

#endif
