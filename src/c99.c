#include "FileReader.h"
#include "PP.h"
#include "SourceMgr.h"
#include "xmalloc.h"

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

  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 4096, 65536, 16483);

  StringTable st;
  StringTable_init(&st, &alloc);

  SourceMgr sm;
  SourceMgr_init(&sm);

  // Read the source file
  BufferZ source;
  if (!FileReader_readPath(argv[1], &source)) {
    fprintf(stderr, "Error: Cannot read file '%s'\n", argv[1]);
    return 1;
  }

  SourceBuffer *sb = xmalloc(sizeof(SourceBuffer));
  SourceBuffer_init(sb, &source, StringTable_getString(&st, StringRef_fromCString(argv[1])), NULL);
  SourceMgr_addBuffer(&sm, sb);

  PP pp;
  PP_init(&pp, &alloc, &sm, sb, &st);

  while (PP_scanLine(&pp))
    ;

  int errors = SourceMgr_hasErrors(&sm);
  PP_done(&pp);
  SourceMgr_done(&sm);
  StringTable_done(&st);
  BumpAlloc_done(&alloc);

  return errors;
}
