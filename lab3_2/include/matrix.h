#ifndef MATMUL_MATRIX_H
#define MATMUL_MATRIX_H

double *matrix_alloc(int side);
void matrix_generate(double *a, double *b, int n);
void matrix_zero(double *matrix, int side);
void matrix_copy_square(double *destination, int destination_stride,
                        const double *source, int source_stride, int side);

#endif
