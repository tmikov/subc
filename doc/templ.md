# templ - Template Processing Tool

The `templ` tool is a simple but powerful template processor for generating C source files from template files with string substitutions. It is designed specifically for the c99 compiler project to support code generation patterns while maintaining deterministic builds through content hashing.

## Overview

`templ` processes template files by performing string substitutions and generates output files with embedded metadata including an MD5 hash for change detection. The tool supports both generation and validation modes.

## Usage

```bash
templ [options] <input-file> <output-file>
```

### Basic Generation
```bash
templ template.h output.h
templ -DTYPE=int -DNAME=IntVector template.h IntVector.h
```

### Validation Mode
```bash
templ --check template.h output.h
templ --check -v -DTYPE=int template.h IntVector.h
```

## Command Line Options

- `--check` - Validation mode: check if output file matches template with current substitutions
- `-v` - Verbose mode: print success messages in addition to errors
- `-DNAME=VALUE` - Define substitution: replace `NAME` with `VALUE` in template
- `-DNAME` - Define substitution: replace `NAME` with empty string

## Template Format

Template files are regular C source files with special placeholder strings that get replaced during processing.

### Substitution Syntax

Substitutions are simple string replacements:
- `TemplateName` → replaced with actual type name
- `ELEMENT_TYPE` → replaced with element type
- `template.h` → replaced with actual header name

### Example Template

**vector.templ.h:**
```c
#ifndef VECTOR_TEMPL_H
#define VECTOR_TEMPL_H

#include <stddef.h>

ELEMENT_TYPE_DECL

typedef struct {
    ELEMENT_TYPE *data;
    size_t size;
    size_t capacity;
} VectorTempl;

VectorTempl *VectorTempl_create(void);
void VectorTempl_pushBack(VectorTempl *vector, ELEMENT_TYPE value);

#endif
```

**Generated from template:**
```bash
templ -DELEMENT_TYPE_DECL= -DVectorTempl=IntVector -DELEMENT_TYPE=int vector.templ.h IntVector.h
```

**IntVector.h:**
```c
/// Generated from vector.templ.h.
/// hash: a1b2c3d4e5f6789012345678901234567890abcd
/// -DELEMENT_TYPE_DECL=
/// -DVectorTempl=IntVector  
/// -DELEMENT_TYPE=int

#line 1 "vector.templ.h"
#ifndef VECTOR_TEMPL_H
#define VECTOR_TEMPL_H

#include <stddef.h>

typedef struct {
    int *data;
    size_t size; 
    size_t capacity;
} IntVector;

IntVector *IntVector_create(void);
void IntVector_pushBack(IntVector *vector, int value);

#endif
```

## Generated File Format

Every generated file contains:
1. **Header comment** with metadata:
   - Source template filename
   - MD5 hash of input + substitutions
   - List of all substitutions used
2. **#line directive** pointing to original template
3. **Processed content** with substitutions applied

### Hash Calculation

The MD5 hash is computed from:
- Complete input file contents
- All substitution definitions (name=value pairs)
- Sorted consistently for reproducible hashes

## Validation Mode

Use `--check` to verify that a generated file matches its template:

```bash
templ --check -DTYPE=int template.h IntVector.h
```

**Validation process:**
1. Read hash from existing output file
2. Compute expected hash from template + substitutions  
3. Compare hashes
4. Exit with code 0 if match, 1 if mismatch

**Verbose validation:**
```bash
templ --check -v -DTYPE=int template.h IntVector.h
# Output: Hash check passed for IntVector.h (hash: a1b2c3...)
```

## Error Handling

`templ` uses fail-fast error handling:
- **File errors**: Cannot read input/output files
- **Hash mismatch**: Validation fails (check mode only)
- **Invalid arguments**: Missing required parameters

Exit codes:
- `0` - Success
- `1` - Error (file I/O, validation failure, invalid arguments)

## Integration with CMake

The c99 project includes CMake functions for automating template operations:

### Template Validation
```cmake
add_template_validation_dependency(my_target
    INPUT_FILE "src/vector.templ.h"
    OUTPUT_FILE "src/IntVector.h" 
    SUBSTITUTIONS "-DTYPE=int" "-DVectorTempl=IntVector"
    REGENERATION_TARGET gen-templates
)
```

### Build Targets
- `validate-templates` - Validate all template files
- `gen-templates` - Regenerate all template files  
- `regenerate-IntVector.h` - Regenerate specific file

### Testing Integration
Template validation runs automatically with `ctest`:
```bash
ctest                    # Includes template validation
ctest -R template_validation  # Just template validation
```

## Best Practices

### Template Design
1. **Use descriptive placeholders**: `ElementType` vs `T`
2. **Include type declarations**: Support complex types with `ELEMENT_TYPE_DECL`
3. **Relative includes**: Use `vector.templ.h` → `IntVector.h` substitutions

### Substitution Naming
1. **CamelCase for identifiers**: `VectorTempl`, `ElementType`
2. **UPPERCASE for types**: `ELEMENT_TYPE`, `KEY_TYPE`
3. **Empty declarations**: `-DELEMENT_TYPE_DECL=` for built-in types

### Development Workflow
1. **Write template** with placeholders
2. **Test generation** with sample substitutions
3. **Add to CMake** with validation/regeneration
4. **Validate regularly** as part of build process

## Examples

### Simple Type Template
```bash
# Generate IntVector from template
templ -DELEMENT_TYPE=int -DVectorTempl=IntVector \
      vector.templ.h IntVector.h

# Validate generated file  
templ --check -DELEMENT_TYPE=int -DVectorTempl=IntVector \
      vector.templ.h IntVector.h
```

### Complex Type Template
```bash
# Generate NodeVector for pointer types
templ -DELEMENT_TYPE_DECL="typedef struct Node Node;" \
      -DELEMENT_TYPE="Node *" -DVectorTempl=NodeVector \
      vector.templ.h NodeVector.h
```

### Header/Source Pair
```bash
# Generate header
templ -DTYPE=int -DContainer=IntVector \
      container.templ.h IntVector.h

# Generate source (with header substitution)
templ -DTYPE=int -DContainer=IntVector \
      -Dcontainer.templ.h=IntVector.h \
      container.templ.c IntVector.c
```

## Implementation Notes

- **String replacement**: Simple find/replace, no regex or complex parsing
- **Line preservation**: `#line` directives maintain debugger compatibility  
- **Hash stability**: Deterministic hash calculation ensures reproducible builds
- **Memory safety**: Uses xmalloc for fail-fast allocation
- **Cross-platform**: Works on all platforms supporting C99

The `templ` tool provides a lightweight alternative to complex template systems while maintaining the simplicity and predictability required for systems programming.