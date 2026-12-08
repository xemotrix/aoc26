#ifndef DAYS_H
#define DAYS_H

#define DAYS                                                                   \
  X(day01)                                                                     \
  X(day02)                                                                     \
  X(day03)                                                                     \
  X(day04)                                                                     \
  X(day05)                                                                     \
  X(day06)                                                                     \
  X(day07)                                                                     \
  X(day08)

#define X(day) void day(const char *input, char *out1, char *out2);
DAYS
#undef X

#endif
