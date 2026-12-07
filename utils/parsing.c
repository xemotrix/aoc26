#include <math.h>
#include <stdlib.h>

int parse_int(const char **input) {
  int num = atoi(*input);
  if (num)
    *input += (int)log10((double)num) + 1;
  else
    (*input)++;
  return num;
}
