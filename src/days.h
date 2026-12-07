#ifndef DAYS_H
#define DAYS_H

#include <result.h>

#define DAYS                                                                   \
  X(day01)                                                                     \
  X(day02)                                                                     \
  X(day03)                                                                     \
  X(day04)                                                                     \
  X(day05)                                                                     \
  X(day06)                                                                     \
  X(day07)

#define X(day) result_t day(const char *input);
DAYS
#undef X

#endif
