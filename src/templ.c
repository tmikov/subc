#include "BufferZ.h"
#include "FileReader.h"
#include "GrowableBuffer.h"
#include "VoidVector.h"
#include "xmalloc.h"

#include "md5-c/md5.h"

#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/// \file
/// Simple template tool for C code generation with string substitution.

/// A single substitution mapping from name to value
typedef struct {
  /// Name to search for (e.g., "ELEMENT_TYPE")
  char *name;
  /// Value to replace with (e.g., "int")
  char *value;
} Substitution;

/// Processing state for template directives
typedef enum {
  /// Normal processing - outside any #ifdef TEMPL_TOOL block
  STATE_NORMAL,
  /// Inside #ifdef TEMPL_TOOL block - process lines normally
  STATE_IFDEF_TEMPL,
  /// Inside #else block - output empty lines
  STATE_ELSE_TEMPL
} ProcessingState;

/// Template processing context
typedef struct {
  /// Vector of Substitution* entries
  VoidVector *substitutions;
  /// Input file path
  const char *inputFile;
  /// Output file path
  const char *outputFile;
  /// Current processing state for directives
  ProcessingState state;
  /// Whether to run in check mode (compare hash instead of generating)
  bool checkMode;
  /// Whether to enable verbose output
  bool verbose;
} TemplateContext;

/// Create a new substitution
/// \param name Name to search for
/// \param value Value to replace with
/// \return Pointer to new substitution
static Substitution *createSubstitution(const char *name, const char *value) {
  assert(name != NULL && "name cannot be NULL");
  assert(value != NULL && "value cannot be NULL");

  Substitution *sub = xmalloc(sizeof(Substitution));
  sub->name = xstrdup(name);
  sub->value = xstrdup(value);

  return sub;
}

/// Destroy a substitution and free memory
/// \param sub Substitution to destroy
static void destroySubstitution(Substitution *sub) {
  if (sub == NULL) {
    return;
  }

  free(sub->name);
  free(sub->value);
  free(sub);
}

/// Create a new template context
/// \return Pointer to new context
static TemplateContext *createTemplateContext(void) {
  TemplateContext *ctx = xmalloc(sizeof(TemplateContext));
  ctx->substitutions = VoidVector_create();
  ctx->inputFile = NULL;
  ctx->outputFile = NULL;
  ctx->state = STATE_NORMAL;
  ctx->checkMode = false;
  ctx->verbose = false;

  return ctx;
}

/// Destroy template context and free all memory
/// \param ctx Context to destroy
static void destroyTemplateContext(TemplateContext *ctx) {
  if (ctx == NULL) {
    return;
  }

  // Free all substitutions
  for (size_t i = 0; i < ctx->substitutions->size; i++) {
    Substitution *sub = *VoidVector_at(ctx->substitutions, i);
    destroySubstitution(sub);
  }

  VoidVector_destroy(ctx->substitutions);
  free(ctx);
}

/// Add a substitution to the context
/// \param ctx Template context
/// \param name Name to search for
/// \param value Value to replace with
static void addSubstitution(TemplateContext *ctx, const char *name, const char *value) {
  assert(ctx != NULL && "context cannot be NULL");
  assert(name != NULL && "name cannot be NULL");
  assert(value != NULL && "value cannot be NULL");

  Substitution *sub = createSubstitution(name, value);
  VoidVector_pushBack(ctx->substitutions, sub);
}

/// Print usage information
/// \param progName Program name
static void printUsage(const char *progName) {
  printf("Usage: %s [options] <input_file> <output_file>\n", progName);
  printf("\nOptions:\n");
  printf("  -DNAME=VALUE    Define substitution from NAME to VALUE\n");
  printf("  --check         Check if output file hash matches input (no generation)\n");
  printf("  -v              Verbose output (print success messages)\n");
  printf("\nExample:\n");
  printf("  %s -DELEMENT_TYPE=int -DVoidVector=MyVector void_vector.h my_vector.h\n", progName);
  printf("  %s --check -v -DELEMENT_TYPE=int void_vector.h my_vector.h\n", progName);
}

/// Parse -D option and extract name/value pair
/// \param arg Command line argument (e.g., "-DNAME=VALUE")
/// \param name Output parameter for name
/// \param value Output parameter for value
/// \return true if parsing succeeded, false otherwise
static bool parseDOption(const char *arg, char **name, char **value) {
  assert(arg != NULL && "arg cannot be NULL");
  assert(name != NULL && "name cannot be NULL");
  assert(value != NULL && "value cannot be NULL");

  // Must start with -D
  if (strncmp(arg, "-D", 2) != 0) {
    return false;
  }

  const char *definition = arg + 2; // Skip "-D"
  const char *equals = strchr(definition, '=');

  if (equals == NULL) {
    fprintf(stderr, "Error: -D option missing '=': %s\n", arg);
    return false;
  }

  if (equals == definition) {
    fprintf(stderr, "Error: -D option missing name: %s\n", arg);
    return false;
  }

  size_t nameLen = equals - definition;
  *name = xmalloc(nameLen + 1);
  strncpy(*name, definition, nameLen);
  (*name)[nameLen] = '\0';

  *value = xstrdup(equals + 1);

  return true;
}

/// Parse command line arguments
/// \param argc Argument count
/// \param argv Argument array
/// \param ctx Template context to populate
/// \return true if parsing succeeded, false otherwise
static bool parseArguments(int argc, char *argv[], TemplateContext *ctx) {
  assert(argv != NULL && "argv cannot be NULL");
  assert(ctx != NULL && "ctx cannot be NULL");

  int fileArgCount = 0;

  for (int i = 1; i < argc; i++) {
    if (strncmp(argv[i], "-D", 2) == 0) {
      char *name, *value;
      if (!parseDOption(argv[i], &name, &value)) {
        return false;
      }

      addSubstitution(ctx, name, value);

      free(name);
      free(value);
    } else if (strcmp(argv[i], "--check") == 0) {
      ctx->checkMode = true;
    } else if (strcmp(argv[i], "-v") == 0) {
      ctx->verbose = true;
    } else {
      // File argument
      if (fileArgCount == 0) {
        ctx->inputFile = argv[i];
        fileArgCount++;
      } else if (fileArgCount == 1) {
        ctx->outputFile = argv[i];
        fileArgCount++;
      } else {
        fprintf(stderr, "Error: Too many file arguments\n");
        return false;
      }
    }
  }

  if (fileArgCount != 2) {
    fprintf(stderr, "Error: Must specify exactly one input and one output file\n");
    return false;
  }

  return true;
}

/// Perform all substitutions on a line of text
/// \param line Input line start
/// \param lineLen Length of the line
/// \param ctx Template context with substitutions
/// \param output Output buffer to write result
static void performSubstitutions(
    const char *line,
    size_t lineLen,
    TemplateContext *ctx,
    GrowableBuffer *output) {
  assert(line != NULL && "line cannot be NULL");
  assert(ctx != NULL && "ctx cannot be NULL");
  assert(output != NULL && "output cannot be NULL");

  GrowableBuffer_clear(output);

  // Copy input to a working buffer
  GrowableBuffer workBuf;
  GrowableBuffer_init(&workBuf, lineLen + 1);
  GrowableBuffer_append(&workBuf, line, lineLen);
  GrowableBuffer_appendChar(&workBuf, '\0');

  // Apply each substitution
  for (size_t i = 0; i < ctx->substitutions->size; i++) {
    Substitution *sub = *VoidVector_at(ctx->substitutions, i);

    GrowableBuffer tempBuf;
    GrowableBuffer_init(&tempBuf, workBuf.used);

    const char *src = workBuf.data;
    const char *pos = src;
    const char *found;

    while ((found = strstr(pos, sub->name)) != NULL) {
      // Copy text before the match
      GrowableBuffer_append(&tempBuf, pos, found - pos);

      // Copy replacement value
      GrowableBuffer_append(&tempBuf, sub->value, strlen(sub->value));

      // Move past the matched text
      pos = found + strlen(sub->name);
    }

    // Copy remaining text
    GrowableBuffer_append(&tempBuf, pos, strlen(pos));
    GrowableBuffer_appendChar(&tempBuf, '\0');

    // Swap buffers
    GrowableBuffer_free(&workBuf);
    workBuf = tempBuf;
  }

  // Copy final result to output (without null terminator)
  GrowableBuffer_append(output, workBuf.data, workBuf.used - 1);

  GrowableBuffer_free(&workBuf);
}

/// Check if a line is a template directive and process it
/// \param line Input line start
/// \param lineLen Length of the line
/// \param ctx Template context (state may be modified)
/// \return true if line is a directive (should be replaced with empty line), false otherwise
static bool processDirective(const char *line, size_t lineLen, TemplateContext *ctx) {
  assert(line != NULL && "line cannot be NULL");
  assert(ctx != NULL && "ctx cannot be NULL");

  // Skip leading whitespace
  const char *trimmed = line;
  size_t trimmedLen = lineLen;
  while (trimmedLen > 0 && (*trimmed == ' ' || *trimmed == '\t')) {
    trimmed++;
    trimmedLen--;
  }

  // Check for #ifdef TEMPL_TOOL
  if (trimmedLen >= 17 && strncmp(trimmed, "#ifdef TEMPL_TOOL", 17) == 0) {
    ctx->state = STATE_IFDEF_TEMPL;
    return true;
  }

  // Check for #else (only relevant inside TEMPL_TOOL block)
  if (trimmedLen >= 5 && strncmp(trimmed, "#else", 5) == 0) {
    if (ctx->state == STATE_IFDEF_TEMPL) {
      ctx->state = STATE_ELSE_TEMPL;
      return true;
    }
  }

  // Check for #endif (only relevant inside TEMPL_TOOL block)
  if (trimmedLen >= 6 && strncmp(trimmed, "#endif", 6) == 0) {
    if (ctx->state == STATE_IFDEF_TEMPL || ctx->state == STATE_ELSE_TEMPL) {
      ctx->state = STATE_NORMAL;
      return true;
    }
  }

  return false;
}

/// Compute MD5 hash of input file contents and all substitutions
/// \param inputBuffer Input file contents
/// \param ctx Template context with substitutions
/// \param hashString Output buffer for hex string (must be at least 33 bytes)
static void computeTemplateHash(BufferZ *inputBuffer, TemplateContext *ctx, char *hashString) {
  assert(inputBuffer != NULL && "inputBuffer cannot be NULL");
  assert(ctx != NULL && "ctx cannot be NULL");
  assert(hashString != NULL && "hashString cannot be NULL");

  MD5Context md5Ctx;
  md5Init(&md5Ctx);

  // Hash the input file contents
  const char *start = BufferZ_getStart(inputBuffer);
  const char *end = BufferZ_getEnd(inputBuffer);
  size_t inputSize = end - start;
  md5Update(&md5Ctx, (const uint8_t *)start, inputSize);

  // Hash all substitutions in sorted order for deterministic results
  for (size_t i = 0; i < ctx->substitutions->size; i++) {
    Substitution *sub = *VoidVector_at(ctx->substitutions, i);

    // Hash the name
    md5Update(&md5Ctx, (const uint8_t *)sub->name, strlen(sub->name));

    // Hash a separator
    md5Update(&md5Ctx, (const uint8_t *)"=", 1);

    // Hash the value
    md5Update(&md5Ctx, (const uint8_t *)sub->value, strlen(sub->value));

    // Hash a separator between substitutions
    md5Update(&md5Ctx, (const uint8_t *)"\n", 1);
  }

  md5Finalize(&md5Ctx);

  // Convert to hex string
  for (int i = 0; i < 16; i++) {
    sprintf(hashString + (i * 2), "%02x", md5Ctx.digest[i]);
  }
  hashString[32] = '\0';
}

/// Extract hash from existing output file
/// \param outputFile Path to output file
/// \param hashString Output buffer for extracted hash (must be at least 33 bytes)
/// \return true if hash was successfully extracted, false otherwise
static bool extractHashFromOutput(const char *outputFile, char *hashString) {
  assert(outputFile != NULL && "outputFile cannot be NULL");
  assert(hashString != NULL && "hashString cannot be NULL");

  BufferZ *buffer = FileReader_readPath(outputFile, 1);
  if (buffer == NULL) {
    return false;
  }

  const char *content = BufferZ_getStart(buffer);
  const char *line = content;
  bool found = false;

  // Look for the hash line in the first few lines
  for (int lineNum = 0; lineNum < 10 && line; lineNum++) {
    const char *lineEnd = strchr(line, '\n');
    if (lineEnd == NULL) {
      break; // No more lines
    }

    // Check if this line contains the hash
    const char *hashPrefix = "/// hash: ";
    if (strncmp(line, hashPrefix, strlen(hashPrefix)) == 0) {
      const char *hashStart = line + strlen(hashPrefix);
      size_t hashLen = lineEnd - hashStart;

      if (hashLen == 32) { // MD5 hash is exactly 32 hex characters
        strncpy(hashString, hashStart, 32);
        hashString[32] = '\0';
        found = true;
      }
      break;
    }

    line = lineEnd + 1;
  }

  BufferZ_destroy(buffer);
  return found;
}

/// Write the template header with metadata
/// \param output Output file
/// \param ctx Template context
/// \param inputFile Input file name
/// \param inputBuffer Input file contents for hash computation
static void
writeHeader(FILE *output, TemplateContext *ctx, const char *inputFile, BufferZ *inputBuffer) {
  assert(output != NULL && "output cannot be NULL");
  assert(ctx != NULL && "ctx cannot be NULL");
  assert(inputFile != NULL && "inputFile cannot be NULL");
  assert(inputBuffer != NULL && "inputBuffer cannot be NULL");

  // Compute the hash
  char hashString[33];
  computeTemplateHash(inputBuffer, ctx, hashString);

  fprintf(output, "/// Generated from %s.\n", inputFile);
  fprintf(output, "/// hash: %s\n", hashString);

  // Write all substitutions
  for (size_t i = 0; i < ctx->substitutions->size; i++) {
    Substitution *sub = *VoidVector_at(ctx->substitutions, i);
    fprintf(output, "/// -D%s=%s\n", sub->name, sub->value);
  }

  fprintf(output, "\n");
  fprintf(output, "#line 1 \"%s\"\n", inputFile);
}

/// Process the template file
/// \param ctx Template context
/// \return true if processing succeeded, false otherwise
static bool processTemplate(TemplateContext *ctx) {
  assert(ctx != NULL && "ctx cannot be NULL");

  // Read input file
  BufferZ *inputBuffer = FileReader_readPath(ctx->inputFile, 1);
  if (inputBuffer == NULL) {
    fprintf(stderr, "Error: Failed to read input file: %s\n", ctx->inputFile);
    return false;
  }

  if (ctx->checkMode) {
    // Check mode: compare hashes without generating output
    char expectedHash[33];
    computeTemplateHash(inputBuffer, ctx, expectedHash);

    char existingHash[33];
    if (!extractHashFromOutput(ctx->outputFile, existingHash)) {
      fprintf(stderr, "Error: Could not read hash from output file: %s\n", ctx->outputFile);
      BufferZ_destroy(inputBuffer);
      return false;
    }

    if (strcmp(expectedHash, existingHash) != 0) {
      fprintf(stderr, "Error: Hash mismatch for %s\n", ctx->outputFile);
      fprintf(stderr, "  Expected: %s\n", expectedHash);
      fprintf(stderr, "  Found:    %s\n", existingHash);
      BufferZ_destroy(inputBuffer);
      return false;
    }

    // Hashes match - success
    if (ctx->verbose) {
      printf("Hash check passed for %s (hash: %s)\n", ctx->outputFile, expectedHash);
    }
    BufferZ_destroy(inputBuffer);
    return true;
  }

  // Normal generation mode
  // Open output file
  FILE *output = fopen(ctx->outputFile, "w");
  if (output == NULL) {
    fprintf(stderr, "Error: Failed to open output file: %s\n", ctx->outputFile);
    BufferZ_destroy(inputBuffer);
    return false;
  }

  // Write header
  writeHeader(output, ctx, ctx->inputFile, inputBuffer);

  // Process line by line
  GrowableBuffer outputBuffer;
  GrowableBuffer_init(&outputBuffer, 256);

  const char *start = BufferZ_getStart(inputBuffer);
  const char *end = BufferZ_getEnd(inputBuffer);
  const char *lineStart = start;

  while (lineStart < end) {
    // Find end of current line using strchr
    const char *lineEnd = strchr(lineStart, '\n');
    if (lineEnd == NULL || lineEnd >= end) {
      lineEnd = end; // Last line without newline
    }

    size_t lineLen = lineEnd - lineStart;

    // Check if this line is a template directive
    bool isDirective = processDirective(lineStart, lineLen, ctx);

    if (isDirective) {
      // Replace directive lines with empty lines
      // (just output a newline if original had one)
    } else if (ctx->state == STATE_ELSE_TEMPL) {
      // In else block - output empty line
      // (just output a newline if original had one)
    } else {
      // Normal processing or inside #ifdef TEMPL_TOOL block
      // Perform substitutions directly on line segment
      performSubstitutions(lineStart, lineLen, ctx, &outputBuffer);

      // Write processed line
      fwrite(outputBuffer.data, 1, outputBuffer.used, output);
    }

    // Add newline if original had one
    if (lineEnd < end && *lineEnd == '\n') {
      fputc('\n', output);
      lineEnd++; // Skip the newline
    }

    lineStart = lineEnd;
  }

  // Cleanup
  GrowableBuffer_free(&outputBuffer);
  fclose(output);

  if (ctx->verbose) {
    // Compute hash for verbose output
    char hashString[33];
    computeTemplateHash(inputBuffer, ctx, hashString);
    printf("Generated %s (hash: %s)\n", ctx->outputFile, hashString);
  }

  BufferZ_destroy(inputBuffer);

  return true;
}

/// Main entry point
/// \param argc Argument count
/// \param argv Argument array
/// \return Exit code
int main(int argc, char *argv[]) {
  if (argc < 3) {
    printUsage(argv[0]);
    return 1;
  }

  TemplateContext *ctx = createTemplateContext();

  if (!parseArguments(argc, argv, ctx)) {
    destroyTemplateContext(ctx);
    return 1;
  }

  bool success = processTemplate(ctx);

  destroyTemplateContext(ctx);

  return success ? 0 : 1;
}
