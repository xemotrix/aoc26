#include "days.h"
#include "utils.h"
#include <stdio.h>

typedef result_t (*day)(void);

int main() {
  day days[] = {day01, day02, day03, day04};
  size_t n_days = sizeof(days) / sizeof(days[0]);

  for (size_t i = 0; i < n_days; i++) {
    result_t res = days[i]();
    printf("res day%ld:\n\tpart1: %d\n\tpart2: %d\n", i + 1, res.part1,
           res.part2);
  }

  return 0;
}
