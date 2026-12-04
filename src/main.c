#include "days.h"
#include "utils.h"
#include <stdio.h>

int main() {
  result_t res_arr[] = {day01(), day02(), day03(), day04()};
  size_t size = sizeof(res_arr) / sizeof(res_arr[0]);

  for (size_t i = 0; i < size; i++) {
    printf("res day%ld:\n\tpart1: %d\n\tpart2: %d\n", i + 1, res_arr[i].part1,
           res_arr[i].part2);
  }

  return 0;
}
