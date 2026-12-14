#include "multiply.h"

#include <stddef.h>

void multiply_add(const double *a, const double *b, double *c, int side)
{
    for (int i = 0; i < side; ++i) {
        const double *row_a = a + (size_t)i * side;
        double *row_c = c + (size_t)i * side;

        for (int k = 0; k < side; ++k) {
            double a_ik = row_a[k];
            const double *row_b = b + (size_t)k * side;

            for (int j = 0; j < side; ++j) {
                row_c[j] += a_ik * row_b[j];
            }
        }
    }
}
