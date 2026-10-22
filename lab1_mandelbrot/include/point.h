#ifndef POINT_H
#define POINT_H

#include <stdbool.h>
#include <stddef.h>

typedef struct {
    double x;
    double y;
} Point;

typedef struct {
    Point *data;
    size_t size;
    size_t capacity;
} PointBuffer;

bool point_buffer_init(PointBuffer *buf, size_t capacity);

bool point_buffer_push(PointBuffer *buf, Point p);

bool point_buffer_append(PointBuffer *dst, const PointBuffer *src);

void point_buffer_free(PointBuffer *buf);

#endif
