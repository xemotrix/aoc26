#ifndef DYNAMIC_ARRAY_H
#define DYNAMIC_ARRAY_H

#include <stddef.h>
#include <stdlib.h>

#define DEFARR(type)                                                           \
  typedef struct {                                                             \
    type *elts;                                                                \
    size_t len;                                                                \
    size_t cap;                                                                \
  } type##_array_t;

#define DA_APPEND(xs, x)                                                       \
  do {                                                                         \
    if ((xs).len >= (xs).cap) {                                                \
      (xs).cap = (xs).cap ? (xs).cap * 2 : 16;                                 \
      (xs).elts = realloc((xs).elts, (xs).cap * sizeof((xs).elts[0]));         \
    }                                                                          \
    (xs).elts[(xs).len++] = (x);                                               \
  } while (0)

#define DA_FREE(xs)                                                            \
  do {                                                                         \
    free((xs).elts);                                                           \
    (xs).elts = 0;                                                             \
    (xs).len = 0;                                                              \
    (xs).cap = 0;                                                              \
  } while (0)

#define DA_INIT_CAP(type, capacity)                                            \
  ((type##_array_t){                                                           \
      .elts = malloc(sizeof(type) * (capacity)),                               \
      .len = 0,                                                                \
      .cap = (capacity),                                                       \
  })

#endif
