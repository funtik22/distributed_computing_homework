#ifndef MATVEC_H
#define MATVEC_H

#include <stddef.h>

typedef struct {
    int count;
    int offset;
} Slice;

void *allocate_array(size_t count, size_t item_size);
void generate_input(double *a, double *x, int m, int n);
Slice split_dimension(int length, int parts, int index);
void pack_block(const double *a, int stride, Slice rows, Slice cols,
                double *packed);
void multiply_block(const double *a, const double *x, double *y, int m, int n);

#endif
