#ifndef UTILS_H
#define UTILS_H

#include "../dynamic_array.h"
#include "../point.h"
#include <stddef.h>

typedef struct {
  int part1;
  int part2;
} result_t;

char *read_file(const char *path);

void quicksort_int(int *arr, size_t size);
void quicksort_char(char *arr, size_t size);

#define quicksort(arr, size) _Generic((arr), \
        int*: quicksort_int(arr, size) \
        char*: quicksort_char(arr, size)

#endif
