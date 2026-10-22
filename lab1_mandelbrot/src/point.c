#include "point.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static const size_t INITIAL_CAPACITY = 16;

bool point_buffer_init(PointBuffer *buf, size_t capacity)
{
    buf->data = NULL;
    buf->size = 0;
    buf->capacity = 0;
    if (capacity == 0) {
        return true;
    }
    if (capacity > SIZE_MAX / sizeof(Point)) {
        return false;
    }
    buf->data = malloc(capacity * sizeof(Point));
    if (buf->data == NULL) {
        return false;
    }
    buf->capacity = capacity;
    return true;
}

static bool point_buffer_reserve(PointBuffer *buf, size_t required)
{
    if (required <= buf->capacity) {
        return true;
    }
    size_t new_capacity = buf->capacity == 0 ? INITIAL_CAPACITY : buf->capacity;
    while (new_capacity < required) {
        if (new_capacity > SIZE_MAX / 2) {
            new_capacity = required;
            break;
        }
        new_capacity *= 2;
    }
    if (new_capacity > SIZE_MAX / sizeof(Point)) {
        return false;
    }
    Point *const grown = realloc(buf->data, new_capacity * sizeof(Point));
    if (grown == NULL) {
        return false;
    }
    buf->data = grown;
    buf->capacity = new_capacity;
    return true;
}

bool point_buffer_push(PointBuffer *buf, Point p)
{
    if (buf->size == SIZE_MAX || !point_buffer_reserve(buf, buf->size + 1)) {
        return false;
    }
    buf->data[buf->size] = p;
    buf->size++;
    return true;
}

bool point_buffer_append(PointBuffer *dst, const PointBuffer *src)
{
    if (src->size == 0) {
        return true;
    }
    if (src->size > SIZE_MAX - dst->size || !point_buffer_reserve(dst, dst->size + src->size)) {
        return false;
    }
    memcpy(dst->data + dst->size, src->data, src->size * sizeof(Point));
    dst->size += src->size;
    return true;
}

void point_buffer_free(PointBuffer *buf)
{
    free(buf->data);
    buf->data = NULL;
    buf->size = 0;
    buf->capacity = 0;
}
