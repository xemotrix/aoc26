#include "days.h"
#include <read_file.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

typedef result_t (*day_fn)(const char *);

#define X(day) day,
const day_fn days[] = {DAYS};
#undef X
#define X(day) "input/" #day ".txt",
const char *inputs[] = {DAYS};
#undef X

const size_t n_days = sizeof(days) / sizeof(days[0]);

int main() {
  double total_time = 0;
  for (size_t i = 0; i < n_days; i++) {
    char *input = read_file(inputs[i]);

    clock_t start = clock();
    result_t res = days[i](input);
    double elapsed_ms = (double)(clock() - start) / CLOCKS_PER_SEC * 1000;

    free(input);
    total_time += elapsed_ms;
    printf("res day%ld (%.03fms):\n\tpart1: %d\n\tpart2: %d\n", i + 1,
           elapsed_ms, res.part1, res.part2);
  }
  printf("total time: %.03fms\n", total_time);
  return 0;
}
