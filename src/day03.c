#include "days.h"
#include <dynamic_array.h>
#include <point.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

DEFARR(point_t);
typedef struct {
  const char *raw;
  point_t_array_t points;
  size_t w;
  size_t h;
} board_data_t;

static bool in_bounds(board_data_t data, point_t p_a) {
  return !(p_a.y < 0 || p_a.y >= data.h || p_a.x < 0 || p_a.x >= data.w);
}

static bool has_tree(board_data_t data, point_t point) {
  if (!in_bounds(data, point))
    return false;
  int idx = (data.w + 1) * point.y + point.x;
  return data.raw[idx] == '#';
}

static bool check_square(board_data_t data, point_t p_a, point_t p_b) {
  int d_x = p_b.x - p_a.x;
  int d_y = p_b.y - p_a.y;
  point_t c = {.x = p_b.x - d_y, .y = p_b.y + d_x};
  point_t d = {.x = p_a.x - d_y, .y = p_a.y + d_x};
  return has_tree(data, c) && has_tree(data, d);
}

static bool cond_part1(point_t a, point_t b) { return b.y <= a.y; }
static bool cond_part2(point_t a, point_t b) { return b.x > a.x; }

static int count_squares(board_data_t data, bool (*cond)(point_t, point_t)) {
  int n_squares = 0;
  for (int i = 0; i < data.points.len; i++) {
    point_t a = data.points.elts[i];
    for (int j = i + 1; j < data.points.len; j++) {
      point_t b = data.points.elts[j];
      if (cond(a, b) && check_square(data, a, b))
        n_squares++;
    }
  }
  return n_squares;
}

static board_data_t parse(const char *input) {
  int line_len;
  for (line_len = 0; input[line_len] != '\n'; line_len++) {
  }
  line_len++; // account for \n

  point_t_array_t points = {0};
  size_t n_lines = 0;

  for (int i = 0; input[i]; i++) {
    switch (input[i]) {
    case '\n':
      n_lines++;
      break;
    case '#':
      DA_APPEND(points, ((point_t){.x = i % line_len, .y = i / line_len}));
      break;
    }
  }

  return (board_data_t){
      .raw = input,
      .points = points,
      .w = line_len - 1,
      .h = n_lines,
  };
}

void day03(const char *input, char *out1, char *out2) {
  board_data_t bd = parse(input);

  int r1 = count_squares(bd, cond_part1);
  int r2 = count_squares(bd, cond_part2);
  DA_FREE(bd.points);

  sprintf(out1, "%d", r1);
  sprintf(out2, "%d", r2);
}
