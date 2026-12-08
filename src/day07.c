#include "days.h"
#include <assert.h>
#include <ctype.h>
#include <dynamic_array.h>
#include <parsing.h>
#include <point.h>

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_ID_LEN 7

typedef enum {
  RULE_TYPE_OFFSET,
  RULE_TYPE_BETWEEN,
} rule_type_t;

typedef struct rule_t {
  rule_type_t type;
  struct rule_t *next;
  union {
    struct {
      point_t offset;
      struct node_t *ref;
    } offset;
    struct {
      struct node_t *ref_a;
      struct node_t *ref_b;
    } between;
  };
} rule_t;

DEFARR(rule_t);
rule_t_array_t rules;

typedef struct node_t {
  char id[MAX_ID_LEN];
  bool known;
  point_t point;
  rule_t *rule;
} node_t;

DEFARR(node_t);
node_t_array_t nodes;

static void print_node(node_t n) {
  printf("node %s is ", n.id);
  if (n.known) {
    printf("at (%d,%d)\n", n.point.x, n.point.y);
  } else {
    printf("UNKNOWN\n");
  }

  rule_t *r = n.rule;
  while (r) {
    switch (r->type) {
    case RULE_TYPE_OFFSET:
      printf("  - is (%d,%d) from %s\n", r->offset.offset.x, r->offset.offset.y,
             r->offset.ref->id);
      break;
    case RULE_TYPE_BETWEEN:
      printf("  - is between %s and %s\n", r->between.ref_a->id,
             r->between.ref_b->id);
      break;
    }
    r = r->next;
  }
}

static void parse_id(const char **input, char *bfr) {
  int id_idx = 0;
  while (isupper((*input)[id_idx])) {
    bfr[id_idx] = (*input)[id_idx];
    id_idx++;
  }
  *input += id_idx;
}

static node_t *parse_index_for_id(const char **input) {
  size_t input_id_len = 0;
  while (isupper((*input)[input_id_len]))
    input_id_len++;

  for (int i = 0; i < nodes.len; i++) {
    char *node_id = nodes.elts[i].id;
    size_t node_id_len = strlen(node_id);
    size_t len = node_id_len > input_id_len ? node_id_len : input_id_len;
    if (strncmp(node_id, *input, len) == 0) {
      *input += len;
      return &nodes.elts[i];
    }
  }
  *input += input_id_len;
  return 0;
}

static int find_index_for_id(const char *id) {
  for (int i = 0; i < nodes.len; i++) {
    if (strcmp(id, nodes.elts[i].id) == 0) {
      return i;
    }
  }
  assert(false && "index for id");
}

static void prepend_rule(node_t *n, rule_t *r) {
  r->next = n->rule;
  n->rule = r;
}

static void parse(const char *input) {
  const char *input_original = input;

  int n_rules = 0;
  while (*input) {
    assert(isupper(*input));
    node_t n = {
        .id = {0},
        .point = {.x = -1, .y = -1},
        .known = false,
        .rule = NULL,
    };
    parse_id(&input, n.id);
    bool seen = false;
    for (int i = 0; i < nodes.len; i++) {
      if (strncmp(nodes.elts[i].id, n.id, MAX_ID_LEN) == 0) {
        seen = true;
        break;
      }
    }
    if (!seen)
      DA_APPEND(nodes, n);

    while (*input && !isupper(*input)) {
      if (*input == '\n')
        n_rules++;
      input++;
    }
  }

  rules = DA_INIT_CAP(rule_t, n_rules);

  input = input_original;
  while (*input) {
    char buf[MAX_ID_LEN] = {0};
    parse_id(&input, buf);
    int node_idx = find_index_for_id(buf);
    node_t *node = &nodes.elts[node_idx];
    input += strlen(" is ");

    if (*input == 'a') { // is at x,y
      input += strlen("at ");
      node->known = true;
      node->point.x = parse_int(&input);
      assert(*(input++) == ',');
      node->point.y = parse_int(&input);
      assert(*(input++) == '\n');
      continue;
    }

    rule_t rule = {0};
    if (*input == 'b') { // is between a and b
      rule.type = RULE_TYPE_BETWEEN;
      input += strlen("between ");
      rule.between.ref_a = parse_index_for_id(&input);
      input += strlen(" and ");
      rule.between.ref_b = parse_index_for_id(&input);
    } else { // is x,y from a
      rule.type = RULE_TYPE_OFFSET;
      rule.offset.offset.x = parse_int(&input);
      assert(*(input++) == ',');
      rule.offset.offset.y = parse_int(&input);
      input += strlen(" from ");
      rule.offset.ref = parse_index_for_id(&input);
    }

    DA_APPEND(rules, rule);
    prepend_rule(node, &rules.elts[rules.len - 1]);

    assert(*(input++) == '\n');
  }
}

static void invert_rules(node_t *n) {
  assert(n->known);

  rule_t *r = n->rule;
  n->rule = NULL;
  rule_t *next_r;
  rule_t *kept_rules = 0;

  while (r) {
    next_r = r->next;
    switch (r->type) {
    case RULE_TYPE_BETWEEN:
      assert(!(r->between.ref_b->known && r->between.ref_a->known));
      if (!(r->between.ref_b->known || r->between.ref_a->known)) {
        r->next = kept_rules;
        kept_rules = r;
        break;
      }

      node_t *known;
      node_t *unknown;
      if (r->between.ref_a->known) {
        known = r->between.ref_a;
        unknown = r->between.ref_b;
      } else {
        unknown = r->between.ref_a;
        known = r->between.ref_b;
      }

      point_t p = known->point;
      r->type = RULE_TYPE_OFFSET;
      r->offset.ref = n;
      r->offset.offset = (point_t){
          .x = n->point.x - p.x,
          .y = n->point.y - p.y,
      };
      prepend_rule(unknown, r);
      break;
    case RULE_TYPE_OFFSET:
      assert(!r->offset.ref->known);
      node_t *other = r->offset.ref;
      point_t new_offset = {.x = -(r->offset.offset.x),
                            .y = -(r->offset.offset.y)};
      r->offset.offset = new_offset;
      r->offset.ref = n;
      prepend_rule(other, r);
      break;
    }
    r = next_r;
  }
  n->rule = kept_rules;
}

static point_t find_point(node_t *node) {
  assert(node);
  if (node->known) {
    if (node->rule)
      invert_rules(node);
    return node->point;
  }

  rule_t *rule = node->rule;
  node->rule = NULL;
  rule_t *next_rule;
  rule_t *remaining_rules = NULL;

  while (rule) {
    next_rule = rule->next;
    switch (rule->type) {
    case RULE_TYPE_BETWEEN:
      point_t p_a = find_point(rule->between.ref_a);
      point_t p_b = find_point(rule->between.ref_b);
      if (!(rule->between.ref_a->known && rule->between.ref_b->known)) {
        rule->next = remaining_rules;
        remaining_rules = rule;
        break;
      }
      node->known = true;
      node->point = (point_t){
          .x = (p_a.x + p_b.x) / 2,
          .y = (p_a.y + p_b.y) / 2,
      };
      break;
    case RULE_TYPE_OFFSET:
      point_t ref_p = find_point(rule->offset.ref);
      point_t offset = rule->offset.offset;
      if (!(rule->offset.ref->known)) {
        rule->next = remaining_rules;
        remaining_rules = rule;
        break;
      }
      node->known = true;
      node->point = point_add(ref_p, offset);
      break;
    }
    rule = next_rule;
  }

  node->rule = remaining_rules;

  if (!node->known)
    return (point_t){0};

  invert_rules(node);

  return node->point;
}

static int part1(node_t_array_t nodes) {
  node_t *shovel = 0;
  for (int i = 0; i < nodes.len; i++) {
    node_t *n = &nodes.elts[i];
    if (strncmp(n->id, "SHOVEL", MAX_ID_LEN) == 0) {
      find_point(n);
      shovel = n;
    }
  }

  if (shovel)
    print_node(*shovel);
  return 0;
}

typedef struct {
  int64_t *coeffs;
} equation_t;

DEFARR(equation_t);

static int find_index_by_ptr(node_t *n) {
  for (int i = 0; i < nodes.len; i++) {
    if (n == &nodes.elts[i])
      return i;
  }
  assert(false);
}

static int64_t gcd(int64_t a, int64_t b) {
  a = llabs(a);
  b = llabs(b);
  while (b) {
    int64_t t = a % b;
    a = b;
    b = t;
  }
  return a;
}

static void substitute_eq(equation_t eq_a, equation_t eq_b) {
  int target_var = -1;
  int64_t target_coeff_a = 0;
  int64_t target_coeff_b = 0;
  for (int i = 0; i < nodes.len; i++) {
    if (eq_a.coeffs[i]) {
      target_var = i;
      target_coeff_a = eq_a.coeffs[i];
      target_coeff_b = eq_b.coeffs[i];
      break;
    }
  }

  if (target_var == -1) {
    assert(eq_a.coeffs[nodes.len] == 0);
    return;
  }

  if (target_coeff_b == 0)
    return;

  int n_coeffs = 0;
  int last_coeff = 0;
  for (int i = 0; i < nodes.len + 1; i++) {
    int64_t gcd_val = gcd(target_coeff_a, target_coeff_b);
    target_coeff_a /= gcd_val;
    target_coeff_b /= gcd_val;
    eq_b.coeffs[i] =
        eq_b.coeffs[i] * target_coeff_a - eq_a.coeffs[i] * target_coeff_b;
    if (i < nodes.len && eq_b.coeffs[i]) {
      n_coeffs++;
      last_coeff = i;
    }
  }
  if (n_coeffs == 1)
    printf("found: %s == %ld\n", nodes.elts[last_coeff].id,
           eq_b.coeffs[nodes.len] / eq_b.coeffs[last_coeff]);
}

static int part2(node_t_array_t nodes) {
  int x_idx = 0;
  for (int i = 0; i < nodes.len; i++) {
    if (strncmp(nodes.elts[i].id, "X", MAX_ID_LEN) == 0) {
      x_idx = i;
      break;
    }
  }
  equation_t_array_t eqs = {0};
  for (int i = 0; i < nodes.len; i++) {
    node_t *n = &nodes.elts[i];
    if (n->known) {
      equation_t eq = {.coeffs = calloc(nodes.len + 1, sizeof(int64_t))};
      eq.coeffs[i] = 1;
      eq.coeffs[nodes.len] = n->point.y;
      DA_APPEND(eqs, eq);
    }

    if (!n->rule)
      continue;
    rule_t *r = n->rule;
    while (r) {
      equation_t eq = {.coeffs = calloc(nodes.len + 1, sizeof(int64_t))};
      if (r->type == RULE_TYPE_OFFSET) {
        eq.coeffs[i] = 1;
        eq.coeffs[find_index_by_ptr(r->offset.ref)] = -1;
        eq.coeffs[nodes.len] = r->offset.offset.y;
      }
      if (r->type == RULE_TYPE_BETWEEN) {
        eq.coeffs[i] = 2;
        eq.coeffs[find_index_by_ptr(r->between.ref_a)] = -1;
        eq.coeffs[find_index_by_ptr(r->between.ref_b)] = -1;
        eq.coeffs[nodes.len] = 0;
      }
      DA_APPEND(eqs, eq);
      r = r->next;
    }
  }

  for (int j = 0; j < eqs.len; j++) {
    equation_t target = eqs.elts[j];
    for (int i = 0; i < eqs.len; i++) {
      if (i != j)
        substitute_eq(target, eqs.elts[i]);
    }
  }

  printf("\n\n");
  for (int i = 0; i < eqs.len; i++) {
    if (eqs.elts[i].coeffs[x_idx]) {
      for (int j = 0; j < nodes.len; j++) {
        if (eqs.elts[i].coeffs[j])
          printf("%+ld*%s ", eqs.elts[i].coeffs[j], nodes.elts[j].id);
      }
      printf(" = %ld\n", eqs.elts[i].coeffs[nodes.len]);
    }
  }

  return 0;
}

result_t day07(const char *input) {
  parse(input);

  for (int i = 0; i < nodes.len; i++) {
    find_point(&nodes.elts[i]);
  }
  for (int i = 0; i < nodes.len; i++) {
    print_node(nodes.elts[i]);
  }

  int r1 = part1(nodes);
  int r2 = part2(nodes);

  return (result_t){
      .part1 = r1,
      .part2 = r2,
  };
}

// x = 13231
// y = 15187
