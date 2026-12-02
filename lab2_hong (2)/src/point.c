#include "point.h"

#include <float.h>
#include <math.h>

int point_compare(const void *left, const void *right)
{
    const struct point *a = left;
    const struct point *b = right;

    if (a->x != b->x) {
        return (a->x > b->x) - (a->x < b->x);
    }
    return (a->y > b->y) - (a->y < b->y);
}

static int expansion_add(long double *terms, int count, long double value)
{
    int used = 0;
    for (int i = 0; i < count; ++i) {
        long double sum = value + terms[i];
        long double part = sum - value;
        long double error = (value - (sum - part)) + (terms[i] - part);
        if (error != 0) {
            terms[used++] = error;
        }
        value = sum;
    }
    if (value != 0) {
        terms[used++] = value;
    }
    return used;
}

static int exact_orientation(struct point a, struct point b, struct point c)
{
    const long double x[] = {a.x, b.x, c.x, -a.x, -b.x, -c.x};
    const long double y[] = {b.y, c.y, a.y, c.y, a.y, b.y};
    long double terms[12];
    int count = 0;

    for (int i = 0; i < 6; ++i) {
        long double product = x[i] * y[i];
        count = expansion_add(terms, count, fmal(x[i], y[i], -product));
        count = expansion_add(terms, count, product);
    }
    return count == 0 ? 0 : (terms[count - 1] > 0) - (terms[count - 1] < 0);
}

int point_orientation(struct point a, struct point b, struct point c)
{
    long double left = ((long double)b.x - a.x) * ((long double)c.y - a.y);
    long double right = ((long double)b.y - a.y) * ((long double)c.x - a.x);
    long double det = left - right;
    long double magnitude = fabsl(left) + fabsl(right);

    if (LDBL_MAX_EXP >= 2 * DBL_MAX_EXP + 4 &&
        LDBL_MIN_EXP - LDBL_MANT_DIG <= 2 * (DBL_MIN_EXP - DBL_MANT_DIG)) {
        if (magnitude == 0 || fabsl(det) > 16 * LDBL_EPSILON * magnitude) {
            return (det > 0) - (det < 0);
        }
        return exact_orientation(a, b, c);
    }

    return (det > 0) - (det < 0);
}
