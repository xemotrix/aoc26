#include <ctype.h>
#include <math.h>
#include <stdlib.h>

int parse_int(const char **input) {
  int pre_digit_offset = 0;
  while (!isdigit((*input)[pre_digit_offset]))
    pre_digit_offset++;

  int num = atoi(*input);
  if (num)
    *input += (int)log10((double)abs(num)) + 1;
  else
    (*input)++;
  *input += pre_digit_offset;
  return num;
}
