#ifndef PARALLEL_SEARCH_H
#define PARALLEL_SEARCH_H

#include <stdbool.h>
#include <stddef.h>

#include "point.h"

bool parallel_search(size_t npoints, unsigned nthreads, PointBuffer *out);

#endif
