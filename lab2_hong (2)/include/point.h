#ifndef HONG_POINT_H
#define HONG_POINT_H

struct point {
    double x;
    double y;
};

int point_compare(const void *left, const void *right);
int point_orientation(struct point a, struct point b, struct point c);

#endif
