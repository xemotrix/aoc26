#include "include/quicksort.h"
#include <stdio.h>
#include <stdlib.h>

static int partition_int(int *arr, size_t size, size_t pivot_idx) {
  if (pivot_idx >= size)
    return -1;
  int pivot = arr[pivot_idx];
  int left = -1;
  int right = size;

  while (1) {
    do {
      left++;
    } while (arr[left] < pivot);
    do {
      right--;
    } while (arr[right] > pivot);
    if (left >= right)
      break;
    int aux = arr[left];
    arr[left] = arr[right];
    arr[right] = aux;
  }

  int new_pivot_idx = left <= right ? left : right;
  return new_pivot_idx;
}

static int partition_char(char *arr, size_t size, size_t pivot_idx) {
  if (pivot_idx >= size)
    return -1;
  int pivot = arr[pivot_idx];
  int left = -1;
  int right = size;

  while (1) {
    do {
      left++;
    } while (arr[left] < pivot);
    do {
      right--;
    } while (arr[right] > pivot);
    if (left >= right)
      break;
    int aux = arr[left];
    arr[left] = arr[right];
    arr[right] = aux;
  }

  int new_pivot_idx = left <= right ? left : right;
  return new_pivot_idx;
}

void quicksort_int(int *arr, size_t size) {
  if (size <= 1 || !arr)
    return;
  int pivot_idx = partition_int(arr, size, 0);
  if (pivot_idx == -1) {
    printf("bad pivot! \n");
    exit(1);
  }
  quicksort_int(arr, pivot_idx + 1);
  quicksort_int(arr + pivot_idx + 1, size - pivot_idx - 1);
}

void quicksort_char(char *arr, size_t size) {
  if (size <= 1 || !arr)
    return;
  int pivot_idx = partition_char(arr, size, 0);
  if (pivot_idx == -1) {
    printf("bad pivot! \n");
    exit(1);
  }
  quicksort_char(arr, pivot_idx + 1);
  quicksort_char(arr + pivot_idx + 1, size - pivot_idx - 1);
}
