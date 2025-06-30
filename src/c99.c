#include "BufferZ.h"
#include "FileReader.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char *argv[]) {
  printf("c99 compiler v0.0.1\n");

  if (argc < 2) {
    printf("Usage: %s <source-file>\n", argv[0]);
    return 1;
  }

  // Read the source file
  BufferZ source;
  if (!FileReader_readPath(argv[1], &source)) {
    fprintf(stderr, "Error: Cannot read file '%s'\n", argv[1]);
    return 1;
  }

  size_t length = BufferZ_getEnd(&source) - BufferZ_getStart(&source);
  printf("Read %zu bytes from '%s'\n", length, argv[1]);

  // For now, just print the first line
  const char *start = BufferZ_getStart(&source);
  const char *firstNewline = strchr(start, '\n');
  if (firstNewline) {
    printf("First line: %.*s\n", (int)(firstNewline - start), start);
  } else {
    printf("First line: %s\n", start);
  }

  // Clean up
  BufferZ_done(&source);

  return 0;
}
