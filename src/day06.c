#include "days.h"
#include <assert.h>
#include <dynamic_array.h>
#include <parsing.h>
#include <point.h>
#include <stdio.h>
#include <stdlib.h>

const int part2_target_id = 2026;
point_t part2_pos[3] = {
    {.x = 47, .y = 30},
    {.x = 29, .y = 59},
    {.x = 56, .y = 35},
};

typedef struct {
  int *grid;
  int side_len;
  point_t part2_coords[3];
  point_t part2_target;
} grid_t;

typedef struct {
  int from;
  int to;
} edge_t;

DEFARR(edge_t);
typedef int node_t[4];

int max_num;

static edge_t_array_t parse_edges(const char *input) {
  edge_t_array_t edges = {0};
  for (;; input++) {
    switch (*input) {
    case 0:
      return edges;
    case '\n':
      continue;
    default:
      int a = parse_int(&input);
      if (a > max_num)
        max_num = a;
      assert(*input == '-');
      input++;
      while (*input != '\n') {
        if (*input == ',')
          input++;
        int b = parse_int(&input);
        if (b > max_num)
          max_num = b;
        edge_t edge = {.from = a, .to = b};
        DA_APPEND(edges, edge);
      }
      break;
    }
  }
}

static grid_t parse(const char *input) {
  edge_t_array_t edges = parse_edges(input);
  grid_t grid;

  int *degrees = calloc((max_num + 1), sizeof(int));
  node_t *nodes = calloc((max_num + 1), sizeof(node_t));

  // measure degrees and build node table
  for (int i = 0; i < edges.len; i++) {
    int from = edges.elts[i].from;
    int to = edges.elts[i].to;
    degrees[to]++;
    degrees[from]++;

    for (int j = 0; j < 4; j++) {
      if (nodes[to][j] != 0)
        continue;
      nodes[to][j] = from;
      break;
    }
    for (int j = 0; j < 4; j++) {
      if (nodes[from][j] != 0)
        continue;
      nodes[from][j] = to;
      break;
    }
  }

  // find any corner and count degree=3 nodes to get the side of the square
  int corner = 0;
  int n_edges = 0;
  for (int i = 1; i <= max_num; i++) {
    if (degrees[i] == 3)
      n_edges++;
    if (degrees[i] == 2)
      corner = i;
  }
  grid.side_len = n_edges / 4 + 2;

  // for part 2
  if (corner <= 3)
    grid.part2_coords[corner - 1] = (point_t){.x = 0, .y = 0};
  if (corner == part2_target_id)
    grid.part2_target = (point_t){.x = 0, .y = 0};

  // fill the first row from corner
  bool *seen = calloc(max_num + 1, 1);
  seen[corner] = true;
  int (*grid_arr)[grid.side_len] = malloc(grid.side_len * sizeof(*grid_arr));
  grid_arr[0][0] = corner;
  int node = nodes[corner][0];
  for (int x = 1; x < grid.side_len; x++) {
    for (int j = 0; j < 4; j++) {
      int neig = nodes[node][j];
      if (!neig || seen[neig] || degrees[neig] > 3)
        continue;
      seen[node] = true;
      grid_arr[x][0] = node;
      if (node == part2_target_id)
        grid.part2_target = (point_t){.x = x, .y = 0};
      node = neig;
      break;
    }
  }

  // fill the rest of the grid
  node = nodes[corner][1];
  bool flip_x = false;
  for (int y = 1; y < grid.side_len; y++) {
    for (int x = 0; x < grid.side_len; x++) {
      int x_coord = flip_x ? grid.side_len - x - 1 : x;
      grid_arr[x_coord][y] = node;
      if (node <= 3)
        grid.part2_coords[node - 1] = (point_t){.x = x_coord, .y = y};
      if (node == part2_target_id)
        grid.part2_target = (point_t){.x = x_coord, .y = y};
      seen[node] = true;

      // find not seen neig with greatest degree that has itself a seen neig
      // different from node
      int next = 0;
      int max_deg = 0;
      for (int i = 0; i < 4; i++) {
        int candidate = nodes[node][i];
        if (!candidate || seen[candidate])
          continue;
        bool has_seen_neig = false;
        for (int j = 0; j < 4; j++) {
          int neig_neig = nodes[candidate][j];
          if (!neig_neig)
            break;
          if (neig_neig != node && seen[neig_neig]) {
            has_seen_neig = true;
            break;
          }
        }
        if ((has_seen_neig || x == grid.side_len - 1) &&
            degrees[candidate] > max_deg) {
          next = candidate;
          max_deg = degrees[candidate];
        }
      }
      if (!next)
        break;
      node = next;
    }
    flip_x = !flip_x;
  }

  free(seen);
  free(degrees);
  free(nodes);
  grid.grid = (int *)grid_arr;
  return grid;
}

static point_t rotate_cw(point_t point, int side_len) {
  return (point_t){
      .x = side_len - 1 - point.y,
      .y = point.x,
  };
}

static point_t flip_x(point_t point, int side_len) {
  return (point_t){
      .x = side_len - 1 - point.x,
      .y = point.y,
  };
}

static int part1(grid_t grid) {
  int (*grid_arr)[grid.side_len] = (void *)grid.grid;
  return grid_arr[grid.side_len / 2][grid.side_len / 2];
}

static void part2(grid_t grid) {
  int target_flip = 0;
  int target_rot = 0;
  point_t target_offset;

  for (int flip = 0; flip < 2; flip++) {
    for (int rotation = 0; rotation < 4; rotation++) {
      point_t offset = {
          .x = part2_pos[0].x - grid.part2_coords[0].x,
          .y = part2_pos[0].y - grid.part2_coords[0].y,
      };
      point_t proj1 = {
          .x = grid.part2_coords[0].x + offset.x,
          .y = grid.part2_coords[0].y + offset.y,
      };
      point_t proj2 = {
          .x = grid.part2_coords[1].x + offset.x,
          .y = grid.part2_coords[1].y + offset.y,
      };
      point_t proj3 = {
          .x = grid.part2_coords[2].x + offset.x,
          .y = grid.part2_coords[2].y + offset.y,
      };

      if (point_eq(part2_pos[0], proj1) && point_eq(part2_pos[1], proj2) &&
          point_eq(part2_pos[2], proj3)) {
        target_flip = flip;
        target_rot = rotation;
        target_offset = offset;
        goto part2_end;
      }

      for (int p = 0; p < 3; p++)
        grid.part2_coords[p] = rotate_cw(grid.part2_coords[p], grid.side_len);
    }

    for (int p = 0; p < 3; p++)
      grid.part2_coords[p] = flip_x(grid.part2_coords[p], grid.side_len);
  }

part2_end:
  point_t target = grid.part2_target;
  if (target_flip)
    target = flip_x(target, grid.side_len);
  for (int i = 0; i < target_rot; i++)
    target = rotate_cw(target, grid.side_len);
  target.x += target_offset.x;
  target.y += target_offset.y;
  printf("    day6 part2: (%d,%d)\n", target.x, target.y);
}

result_t day06(const char *input) {
  grid_t grid = parse(input);
  int r1 = part1(grid);
  part2(grid);

  free(grid.grid);

  return (result_t){
      .part1 = r1,
      .part2 = 0,
  };
}
