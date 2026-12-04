#include "days.h"
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <utils.h>

DEFARR(char);

static bool test_mask(int mask_size, char_array_t buf) {
  char mask[mask_size + 1];
  memset(mask, 0, mask_size + 1);

  for (int i = 0; i < buf.len; i++) {
    int mask_char = i % mask_size;
    char c = buf.elts[i];

    if (mask[mask_char] == c)
      continue;

    if (c == '?' && mask[mask_char] != 0)
      continue;

    if (mask[mask_char] == 0 || mask[mask_char] == '?') {
      mask[mask_char] = c;
      continue;
    }
    return false;
  }

  return true;
}

static int find_instr(char_array_t buf) {
  int mask_size = 1;
  while (!test_mask(mask_size, buf)) {
    mask_size++;
  }
  return mask_size;
}

static int part1(const char *input) {
  int acc = 0;
  char_array_t buf = {0};
  for (int i = 0;; i++) {
    char c = input[i];
    if (!c)
      break;
    if (c == '\n') {
      acc += find_instr(buf);
      buf.len = 0;
    } else {
      DA_APPEND(buf, c);
    }
  }
  DA_FREE(buf);
  return acc;
}

static int part2(const char *input) {
  char_array_t buf = {0};
  for (int i = 0;; i++) {
    char c = input[i];
    if (!c)
      break;
    if (c == '\n')
      continue;
    DA_APPEND(buf, c);
  }
  int acc = find_instr(buf);
  DA_FREE(buf);
  return acc;
}

result_t day04() {
  char *input = read_file("input/day04.txt");

  return (result_t){
      .part1 = part1(input),
      .part2 = part2(input),
  };
}
