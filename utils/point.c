#include <point.h>

bool point_eq(point_t a, point_t b) { return a.x == b.x && a.y == b.y; }
point_t point_add(point_t a, point_t b) {
  return (point_t){
      .x = a.x + b.x,
      .y = a.y + b.y,
  };
}
