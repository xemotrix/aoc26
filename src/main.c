#include "days.h"
#include "utils.h"
#include <stdio.h>
#include <time.h>

typedef result_t (*day)(void);

int main() {
  day days[] = {day01, day02, day03, day04};
  size_t n_days = sizeof(days) / sizeof(days[0]);

  double total_time = 0;
  for (size_t i = 0; i < n_days; i++) {
    clock_t start = clock();
    result_t res = days[i]();
    double elapsed_ms = (double)(clock() - start) / CLOCKS_PER_SEC * 1000;

    total_time += elapsed_ms;
    printf("res day%ld (%.03fms):\n\tpart1: %d\n\tpart2: %d\n", i + 1,
           elapsed_ms, res.part1, res.part2);
  }
  printf("total time: %.03fms\n", total_time);
  return 0;
}
