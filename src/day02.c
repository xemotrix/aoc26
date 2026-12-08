#include "days.h"
#include <quicksort.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define N_COLORS 6
bool valid[] = {
    ['r'] = true, ['o'] = true, ['y'] = true,
    ['g'] = true, ['b'] = true, ['v'] = true,
};

uint8_t idx[] = {
    ['r'] = 0, ['o'] = 1, ['y'] = 2, ['g'] = 3, ['b'] = 4, ['v'] = 5,
};

char colors_dist[] = "rvbgyo";
uint8_t dist_idx[] = {
    ['r'] = 0, ['v'] = 1, ['b'] = 2, ['g'] = 3, ['y'] = 4, ['o'] = 5,
};

static int part1(const char *input) {
  size_t dist = 0;
  char current = 'r';
  while (1) {
    char instr = *input++;
    if (!instr || instr == '\n')
      break;

    uint8_t curr_idx = idx[current];
    uint8_t next_idx = idx[instr];
    int travel = 0;
    if (next_idx > curr_idx) {
      travel = next_idx - curr_idx;
    } else {
      travel = next_idx + N_COLORS - curr_idx;
    }
    dist += travel;

    current = instr;
  }
  return dist;
}

static int part2(char *input) {
  size_t len = strlen(input);
  while (!valid[input[len - 1]])
    len--;

  for (int i = 0; i < len; i++)
    input[i] = dist_idx[input[i]];

  quicksort_char(input, len);

  for (int i = 0; i < len; i++)
    input[i] = colors_dist[input[i]];

  return part1(input);
}

void day02(const char *input, char *out1, char *out2) {
  int r1 = part1(input);
  int r2 = part2((char *)input);
  sprintf(out1, "%d", r1);
  sprintf(out2, "%d", r2);
}
