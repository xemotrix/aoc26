#include "days.h"
#include <math.h>
#include <string.h>

#define MAX_NUM 9999
bool seen[MAX_NUM];
bool evaluated[MAX_NUM];

DEFARR(int);

typedef enum {
  append,
  multiply,
  divide,
  replace,
  oct,
  bksp,
} button_type_t;

typedef struct {
  button_type_t type;
  union {
    int append;
    int multiply;
    int divide;
    struct {
      int a;
      int b;
    } replace;
  };
} button_t;

DEFARR(button_t);

static int parse_digit(const char **input) {
  int num = atoi(*input);
  if (num)
    *input += (int)log10((double)num) + 1;
  else
    (*input)++;
  return num;
}

button_t_array_t parse(const char *input) {
  button_t_array_t btns = {0};
  for (;; input++) {
    button_t btn;
    switch (*input) {
    case '\n':
    case 0:
      return btns;
    case ' ':
    case '[':
    case ']':
      continue;
    case '*':
      input++;
      int num = parse_digit(&input);
      btn = (button_t){.type = multiply, .multiply = num};
      break;
    case '/':
      input++;
      num = parse_digit(&input);
      btn = (button_t){.type = divide, .divide = num};
      break;
    case 'o':
      btn = (button_t){.type = oct};
      while (*input != ']')
        input++;
      break;
    case 'b':
      btn = (button_t){.type = bksp};
      while (*input != ']')
        input++;
      break;
    default:
      num = parse_digit(&input);
      if (*input != '-') {
        btn = (button_t){.type = append, .append = num};
        break;
      }
      input += 2;
      int num_b = parse_digit(&input);
      btn = (button_t){.type = replace, .replace = {.a = num, .b = num_b}};
    }
    DA_APPEND(btns, btn);
  }
}
int n_evals;

static int eval(int num, button_t btn) {
  n_evals++;
  int aux = 0;
  int digit_multiplier = 1;
  switch (btn.type) {
  case append:
    return num * 10 + btn.append;
  case multiply:
    return num * btn.multiply;
  case divide:
    return num / btn.divide;
  case replace:
    if (!num && !btn.replace.a) // handle [0->X] when num==0
      return btn.replace.b;
    while (num) {
      int dig = num % 10;
      if (dig == btn.replace.a)
        dig = btn.replace.b;
      aux += dig * digit_multiplier;
      num /= 10;
      digit_multiplier *= 10;
    }
    return aux;
  case oct:
    while (num) {
      int dig = num % 8;
      aux += dig * digit_multiplier;
      num /= 8;
      digit_multiplier *= 10;
    }
    return aux;
  case bksp:
    return num / 10;
  }
}

// provide n_elts = 0 for all combinations
static int calc_combis(button_t_array_t btns, size_t n_elts) {
  int_array_t nums = DA_INIT_CAP(int, MAX_NUM);
  int total = 0;
  DA_APPEND(nums, 0);
  seen[0] = true;

  for (size_t round = 0; n_elts == 0 || round < n_elts; round++) {
    int total_before = total;
    int start_len = nums.len;
    for (int prev_idx = 0; prev_idx < start_len; prev_idx++) {
      int prev = nums.elts[prev_idx];
      if (evaluated[prev])
        continue;
      evaluated[prev] = true;

      for (int btn_idx = 0; btn_idx < btns.len; btn_idx++) {
        button_t btn = btns.elts[btn_idx];
        int rs = eval(prev, btn);
        if (rs > MAX_NUM || seen[rs])
          continue;
        seen[rs] = true;
        total += rs;
        DA_APPEND(nums, rs);
      }
    }

    if (total == total_before)
      break;
  }
  DA_FREE(nums);
  return total;
}

static int part1(button_t_array_t btns) { return calc_combis(btns, 3); }
static int part2(button_t_array_t btns) { return calc_combis(btns, 0); }

result_t day05() {
  char *input = read_file("input/day05.txt");
  button_t_array_t buttons = parse(input);

  int r1 = part1(buttons);
  memset(seen, 0, MAX_NUM);
  memset(evaluated, 0, MAX_NUM);
  int r2 = part2(buttons);

  return (result_t){
      .part1 = r1,
      .part2 = r2,
  };
}
