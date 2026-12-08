#include "days.h"
#include <assert.h>
#include <ctype.h>
#include <dynamic_array.h>
#include <math.h>
#include <parsing.h>
#include <point.h>
#include <stdint.h>
#include <string.h>

#define MAX_INITIAL_SEED 16

typedef struct {
  char seed[MAX_INITIAL_SEED];
  int64_t start;
  int64_t len;
} data_t;

// calculates for a given char position c_pos the position where
// it was copied from. 1 indexed
static int64_t calc_prev(int64_t c_pos, int init_len) {
  double c = (double)c_pos;
  int64_t n = (int64_t)ceil((-1 + sqrt(1 + 4 * 2 * (c - init_len))) / 2);
  int64_t write_start_n = (int64_t)((n * (n - 1)) / 2) + 1 + init_len;
  int64_t offset = c_pos - write_start_n;
  int64_t prev = (2 * n - 1) - offset;
  return prev;
}

static void calc_pass(data_t data, char *out) {
  int init_len = strlen(data.seed);
  int out_idx = 0;
  for (int i = 0; i < data.len; i++) {
    int64_t n = data.start + i;
    while (n > init_len)
      n = calc_prev(n, init_len);
    out[out_idx++] = data.seed[n - 1];
  }
  out[out_idx] = 0;
}

static void part2(data_t data, char *out) {
  data.start += 100000000000000;
  calc_pass(data, out);
}

static void part1(data_t data, char *out) { calc_pass(data, out); }

static data_t parse(const char *input) {
  data_t data = {0};

  while (*input && *input != ' ')
    input++;
  input++;

  int idx = 0;
  while (*input && *input != '\n')
    data.seed[idx++] = *input++;

  while (*input && !isdigit(*input))
    input++;
  data.start = parse_int(&input);

  while (*input && !isdigit(*input))
    input++;
  data.len = parse_int(&input);

  return data;
}

void day08(const char *input, char *out1, char *out2) {
  data_t data = parse(input);
  part1(data, out1);
  part2(data, out2);
}
