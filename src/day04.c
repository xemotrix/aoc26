#include "days.h"
#include <stdio.h>
#include <string.h>

typedef struct {
  int mask_size;
  int line_len;
} line_result_t;

static int test_mask(int mask_size, const char *input, char break_char) {
  char mask[mask_size + 1];
  memset(mask, 0, mask_size + 1);

  int n_nls = 0;
  int i;
  for (i = 0;; i++) {
    char c = input[i + n_nls];
    if (c == break_char)
      break;
    if (c == '\n') {
      i--;
      n_nls++;
      continue;
    }

    int mask_char = i % mask_size;
    if (mask[mask_char] == c)
      continue;

    if (c == '?' && mask[mask_char] != 0)
      continue;

    if (mask[mask_char] == 0 || mask[mask_char] == '?') {
      mask[mask_char] = c;
      continue;
    }
    return 0;
  }

  return i;
}

static line_result_t find_instr(const char *input, char break_char) {
  int mask_size = 1;
  int len;
  while (!(len = test_mask(mask_size, input, break_char)))
    mask_size++;

  return (line_result_t){
      .mask_size = mask_size,
      .line_len = len,
  };
}

static int part1(const char *input) {
  int acc = 0;
  while (*input) {
    line_result_t lr = find_instr(input, '\n');
    acc += lr.mask_size;
    input += lr.line_len + 1;
  }

  return acc;
}

static int part2(const char *input) {
  line_result_t lr = find_instr(input, '\0');
  return lr.mask_size;
}

void day04(const char *input, char *out1, char *out2) {
  int r1 = part1(input);
  int r2 = part2(input);

  sprintf(out1, "%d", r1);
  sprintf(out2, "%d", r2);
}
