#ifndef POINT_H
#define POINT_H

typedef struct {
  int x;
  int y;
} point_t;

bool point_eq(point_t a, point_t b);
point_t point_add(point_t a, point_t b);

#endif
