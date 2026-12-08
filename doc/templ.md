# templ - Template Processing Tool

The `templ` tool is a simple but powerful template processor for generating C source files from template files with string substitutions. It is designed specifically for the c99 compiler project to support code generation patterns while maintaining deterministic builds through content hashing. The tool is implemented as a Python script (`utils/utils/templ.py`) for portability and ease of maintenance.

## Overview

`templ` processes template files by performing string substitutions and generates output files with embedded metadata including an MD5 hash for change detection. The tool supports both generation and validation modes.

## Usage

```bash
utils/utils/templ.py [options] <input-file> <output-file>
```

### Basic Generation
```bash
utils/utils/templ.py template.h output.h
utils/utils/templ.py -DTYPE=int -DNAME=IntVector template.h IntVector.h
```

### Validation Mode
```bash
utils/utils/templ.py --check template.h output.h
utils/utils/templ.py --check -v -DTYPE=int template.h IntVector.h
```

## Command Line Options

- `--check` - Validation mode: check if output file matches template with current substitutions
- `-v` - Verbose mode: print success messages in addition to errors
- `-DNAME=VALUE` - Define substitution: replace `NAME` with `VALUE` in template
- `-DNAME` - Define substitution: replace `NAME` with empty string
- `--no-line-directive` - Suppress #line directives in generated output

## Template Format

Template files are regular C source files with special placeholder strings that get replaced during processing.

### Substitution Syntax

Substitutions are simple string replacements:
- `TemplateName` → replaced with actual type name
- `ELEMENT_TYPE` → replaced with element type
- `template.h` → replaced with actual header name

### Import Directive

The `#import` directive allows including the contents of another file:

```c
#import "filename.h"
#import <filename.h>
```

**Key features:**
- Substitutions are applied to each line before checking for directives
- This allows creating `#import` directives via substitution (e.g., `-DIMPORT_LINE='#import "file.h"'`)
- Replaces the `#import` line with the contents of the specified file
- Relative paths are resolved relative to the importing file's directory
- Substitutions are applied to imported files recursively
- Circular imports are detected and result in an error
- Maximum import depth is 100 levels (to prevent infinite recursion)
- Imported file contents always end with a newline
- `#line` directives are automatically inserted to maintain correct source locations (unless `--no-line-directive` is used)
- `#line` paths are the input path as given on the command line, and imported paths joined to it, so a relative input path yields relative paths and the output does not depend on the machine it was generated on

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
utils/templ.py -DELEMENT_TYPE_DECL= -DVectorTempl=IntVector -DELEMENT_TYPE=int vector.templ.h IntVector.h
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
- Complete input file contents (including all imported files)
- All substitution definitions (name=value pairs)
- Files are hashed in sorted order for reproducible results
- Imported files are included in the hash calculation

## Validation Mode

Use `--check` to verify that a generated file matches its template:

```bash
utils/templ.py --check -DTYPE=int template.h IntVector.h
```

**Validation process:**
1. Read hash from existing output file
2. Compute expected hash from template + substitutions
3. Compare hashes
4. Exit with code 0 if match, 1 if mismatch

**Verbose validation:**
```bash
utils/templ.py --check -v -DTYPE=int template.h IntVector.h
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
utils/templ.py -DELEMENT_TYPE=int -DVectorTempl=IntVector \
         vector.templ.h IntVector.h

# Validate generated file
utils/templ.py --check -DELEMENT_TYPE=int -DVectorTempl=IntVector \
         vector.templ.h IntVector.h
```

### Complex Type Template
```bash
# Generate NodeVector for pointer types
utils/templ.py -DELEMENT_TYPE_DECL="typedef struct Node Node;" \
         -DELEMENT_TYPE="Node *" -DVectorTempl=NodeVector \
         vector.templ.h NodeVector.h
```

### Header/Source Pair
```bash
# Generate header
utils/templ.py -DTYPE=int -DContainer=IntVector \
         container.templ.h IntVector.h

# Generate source (with header substitution)
utils/templ.py -DTYPE=int -DContainer=IntVector \
         -Dcontainer.templ.h=IntVector.h \
         container.templ.c IntVector.c
```

### Using #import Directive

**common_types.h:**
```c
typedef struct {
    double x, y;
} Point2D;

typedef struct {
    double x, y, z;
} Point3D;
```

**vector3d.templ.h:**
```c
#ifndef VECTOR3D_TEMPL_H
#define VECTOR3D_TEMPL_H

#import "common_types.h"

typedef struct {
    ELEMENT_TYPE *data;
    size_t size;
    size_t capacity;
} VectorTempl;

void VectorTempl_pushBack(VectorTempl *v, ELEMENT_TYPE item);

#endif
```

**Generate with import:**
```bash
utils/templ.py -DVectorTempl=Point3DVector -DELEMENT_TYPE=Point3D \
         vector3d.templ.h Point3DVector.h
```

**Result includes imported content with proper #line directives:**
```c
/// Generated from vector3d.templ.h.
/// hash: abc123...
/// -DVectorTempl=Point3DVector
/// -DELEMENT_TYPE=Point3D

#line 1 "vector3d.templ.h"
#ifndef VECTOR3D_TEMPL_H
#define VECTOR3D_TEMPL_H

#line 1 "common_types.h"
typedef struct {
    double x, y;
} Point2D;

typedef struct {
    double x, y, z;
} Point3D;
#line 5 "vector3d.templ.h"

typedef struct {
    Point3D *data;
    size_t size;
    size_t capacity;
} Point3DVector;

void Point3DVector_pushBack(Point3DVector *v, Point3D item);

#endif
```

## Implementation Notes

- **Language**: Implemented in Python for portability and ease of maintenance
- **String replacement**: Simple find/replace, no regex or complex parsing
- **Line preservation**: `#line` directives maintain debugger compatibility
- **Hash stability**: Deterministic MD5 hash calculation ensures reproducible builds
- **Cross-platform**: Works on all platforms with Python 3 support
- **No external dependencies**: Uses only Python standard library modules

The `utils/templ.py` tool provides a lightweight alternative to complex template systems while maintaining the simplicity and predictability required for systems programming. The Python implementation offers better portability across different platforms compared to a compiled C version, while maintaining the same interface and functionality.
