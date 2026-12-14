#include "matrix.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

double *matrix_alloc(int side)
{
    size_t width = (size_t)side;
    if (width > SIZE_MAX / sizeof(double) / width) {
        return NULL;
    }
    return malloc(width * width * sizeof(double));
}

static double next_value(uint32_t *state)
{
    *state = *state * UINT32_C(1664525) + UINT32_C(1013904223);
    return (int)(*state >> 28) - 8;
}

void matrix_generate(double *a, double *b, int n)
{
    uint32_t state_a = UINT32_C(12345);
    uint32_t state_b = UINT32_C(98765);
    size_t elements = (size_t)n * n;

    for (size_t index = 0; index < elements; ++index) {
        a[index] = next_value(&state_a);
        b[index] = next_value(&state_b);
    }
}

void matrix_zero(double *matrix, int side)
{
    size_t elements = (size_t)side * side;
    for (size_t index = 0; index < elements; ++index) {
        matrix[index] = 0.0;
    }
}

void matrix_copy_square(double *destination, int destination_stride,
                        const double *source, int source_stride, int side)
{
    for (int row = 0; row < side; ++row) {
        memcpy(destination + (size_t)row * destination_stride,
               source + (size_t)row * source_stride,
               (size_t)side * sizeof(*source));
    }
}
