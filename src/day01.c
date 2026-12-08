#include "days.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define MAX_SIZE 999
#define N_TOP 3

int map[MAX_SIZE];

static int part1() {
  int top[3] = {-1, -1, -1};
  int top_idx[3] = {0};

  for (size_t i = 0; i < MAX_SIZE; i++) {
    int n = map[i];
    for (int j = N_TOP - 1; j >= 0; j--) {
      if (n < top[j])
        continue;
      for (int k = 0; k < j; k++) {
        top[k] = top[k + 1];
        top_idx[k] = top_idx[k + 1];
      }
      top[j] = n;
      top_idx[j] = i;
      break;
    }
  }

  int res = 1;

  for (size_t i = 0; i < N_TOP; i++) {
    res *= top_idx[i];
  }
  return res;
}

static int part2() {
  int top[3] = {-1, -1, -1};
  int top_idx[3] = {0};

  for (size_t i = 0; i < MAX_SIZE; i++) {
    int n = 10000 - map[i];
    if (n == 10000)
      continue;
    for (int j = N_TOP - 1; j >= 0; j--) {
      if (n < top[j])
        continue;
      for (int k = 0; k < j; k++) {
        top[k] = top[k + 1];
        top_idx[k] = top_idx[k + 1];
      }
      top[j] = n;
      top_idx[j] = i;
      break;
    }
  }

  int res = 1;

  for (size_t i = 0; i < N_TOP; i++) {
    res *= top_idx[i];
  }
  return res;
}

void day01(const char *input, char *out1, char *out2) {
  char c;
  int acc = 0;
  while ((c = *input++)) {
    if (c == '\n') {
      map[acc]++;
      acc = 0;
      continue;
    }
    acc *= 10;
    acc += (int)(c - '0');
  }
  int r1 = part1();
  int r2 = part2();
  sprintf(out1, "%d", r1);
  sprintf(out2, "%d", r2);
}
