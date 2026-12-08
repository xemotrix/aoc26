#include "days.h"
#include <read_file.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef void (*day_fn)(const char *, char *, char *);

#define X(day) day,
const day_fn days[] = {DAYS};
#undef X
#define X(day) "input/" #day ".txt",
const char *inputs[] = {DAYS};
#undef X

const size_t n_days = sizeof(days) / sizeof(days[0]);

#define MAX_OUTPUT_SIZE 64

int main() {
  double total_time = 0;
  char out1[MAX_OUTPUT_SIZE];
  char out2[MAX_OUTPUT_SIZE];
  for (size_t i = 0; i < n_days; i++) {
    char *input = read_file(inputs[i]);
    memset(out1, 0, MAX_OUTPUT_SIZE);
    memset(out2, 0, MAX_OUTPUT_SIZE);
    clock_t start = clock();
    days[i](input, out1, out2);
    double elapsed_ms = (double)(clock() - start) / CLOCKS_PER_SEC * 1000;

    free(input);
    total_time += elapsed_ms;
    printf("res day%ld (%.03fms):\n\tpart1: %s\n\tpart2: %s\n", i + 1,
           elapsed_ms, out1, out2);
  }
  printf("total time: %.03fms\n", total_time);
  return 0;
}
