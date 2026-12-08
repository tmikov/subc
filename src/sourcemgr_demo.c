/// \file sourcemgr_demo.c
/// Simple demonstration of SourceMgr functionality.

#include "FileReader.h"
#include "SourceMgr.h"
#include "xmalloc.h"

#include <stdio.h>
#include <string.h>

int main(int argc, char **argv) {
  // Initialize SourceMgr
  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 4096, 65536, 16384);
  StringTable st;
  StringTable_init(&st, &alloc);
  SourceMgr sm;
  SourceMgr_init(&sm);

  // Create some test source content
  const char *content1 =
      "int main() {\n"
      "  int x = undeclared;\n"
      "  return x + 3.14159;\n"
      "}\n";

  const char *content2 =
      "void helper() {\n"
      "  int unused = 42;\n"
      "}\n";

  // Create buffers
  BufferZ bufferZ1, bufferZ2;
  BufferZ_init(&bufferZ1, content1, content1 + strlen(content1), NULL, NULL);
  BufferZ_init(&bufferZ2, content2, content2 + strlen(content2), NULL, NULL);

  SourceBuffer *sb1 = xmalloc(sizeof(SourceBuffer));
  SourceBuffer *sb2 = xmalloc(sizeof(SourceBuffer));

  SourceBuffer_init(
      sb1, &bufferZ1, StringTable_getString(&st, StringRef_fromCString("main.c")), NULL);
  SourceBuffer_init(
      sb2, &bufferZ2, StringTable_getString(&st, StringRef_fromCString("helper.c")), NULL);

  // Add buffers to SourceMgr
  SourceMgr_addBuffer(&sm, sb1);
  SourceMgr_addBuffer(&sm, sb2);

  printf("=== SourceMgr Demo ===\n\n");

  // Report error in main.c
  SMLoc errorLoc = content1 + 23; // Points to "undeclared"
  SourceMgr_reportError(&sm, errorLoc, "use of undeclared identifier '%s'", "undeclared");

  // Report warning with range
  SMRange conversionRange = {content1 + 48, content1 + 55}; // "3.14159"
  SourceMgr_reportWarningWithRange(
      &sm, conversionRange, WARN_IMPLICIT_CONVERSION, "implicit conversion from 'double' to 'int'");

  // Report warning in helper.c
  SMLoc unusedLoc = content2 + 22; // Points to "unused"
  SourceMgr_reportWarning(&sm, unusedLoc, WARN_UNUSED_VARIABLE, "unused variable 'unused'");

  // Demonstrate warning control
  printf("\n--- Disabling unused variable warnings ---\n");
  SourceMgr_setWarningState(&sm, WARN_UNUSED_VARIABLE, WARN_STATE_DISABLED);

  // This warning won't be shown
  SourceMgr_reportWarning(&sm, unusedLoc, WARN_UNUSED_VARIABLE, "this won't be displayed");

  // Turn warnings into errors
  printf("\n--- Treating implicit conversion as error ---\n");
  SourceMgr_setWarningState(&sm, WARN_IMPLICIT_CONVERSION, WARN_STATE_ERROR);

  // This will be reported as an error
  SourceMgr_reportWarningWithRange(
      &sm, conversionRange, WARN_IMPLICIT_CONVERSION, "implicit conversion loses precision");

  // Show statistics
  printf("\n=== Diagnostic Summary ===\n");
  printf("Errors: %u\n", SourceMgr_getErrorCount(&sm));
  printf("Warnings: %u\n", SourceMgr_getWarningCount(&sm));
  printf("Compilation %s\n", SourceMgr_hasErrors(&sm) ? "failed" : "succeeded");

  // Save the error status before cleanup
  int hasErrors = SourceMgr_hasErrors(&sm);

  // Clean up
  SourceMgr_done(&sm);
  StringTable_done(&st);
  BumpAlloc_done(&alloc);

  return hasErrors ? 1 : 0;
}
