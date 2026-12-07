#include <read_file.h>
#include <stdio.h>
#include <stdlib.h>

char *read_file(const char *path) {
  FILE *f = fopen(path, "r");
  fseek(f, 0, SEEK_END);
  long size = ftell(f);
  char *bfr = malloc(size + 1);
  rewind(f);
  size_t bread = fread(bfr, 1, size, f);
  if (bread != size)
    return 0;
  bfr[size] = 0;
  return bfr;
}
