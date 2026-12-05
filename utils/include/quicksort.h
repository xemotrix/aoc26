#ifndef QUICKSORT_H
#define QUICKSORT_H

#include <stddef.h>

void quicksort_int(int *arr, size_t size);
void quicksort_char(char *arr, size_t size);

#define quicksort(arr, size) _Generic((arr), \
        int*: quicksort_int(arr, size) \
        char*: quicksort_char(arr, size)

#endif
