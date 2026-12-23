# The corpus of the parser: results

2026-12-22, macOS 2026-12-23.

## Is the goal met?

The goal: every system header that the reference compilers accept parses without an error or a
warning, and its layouts, bit-fields, enumeration constants and declared types are those of the
references.

- **Linux, x86-64 and AArch64: met,** for GCC 13 and Clang 18 and the packages listed at the end.
- **macOS, x86-64 and arm64: met, but for the types of the constants of wide enumerations,** for
  Apple clang 21 and the SDK 27.2. Apple clang gives those constants other types than Clang 18,
  which subc follows (see "Results").

## What was measured

The header sweep includes each system header alone. With `--parse`, subc parses every header whose
preprocessed text is the same as the reference's. GCC and Clang then check what subc says about it:
sizes, alignments, offsets, the bits of each named bit-field, the values and types of the
enumeration constants, and the types of the typedef names, members, objects and functions. Clang's
AST of the text tells what subc must have said something about, and the declared types in the words
of the source. A header that a reference rejects on its own, preprocessed with subc's macros and
its answers to the feature tests, is not checked. It is recorded in `utils/sweep-rejected.txt`, and
for macOS in `utils/sweep-rejected-macos.txt`. On macOS Apple clang is the only reference.

subc was a Release build made with GCC, on the Mac with Apple clang. The commands, run from the
root of the repository:

```bash
# x86-64 Linux
python3 -B utils/sweep-system-headers.py --subc SUBC --native --cc gcc \
    --promised utils/sweep-promised.txt --expected utils/sweep-expected.txt \
    --parse --parse-cc gcc --parse-cc clang --rejected utils/sweep-rejected.txt

# AArch64 Linux
python3 -B utils/sweep-system-headers.py --subc SUBC --subc-arg=--target=aarch64-linux-gnu \
    --native --cc aarch64-linux-gnu-gcc \
    --promised utils/sweep-promised.txt --expected utils/sweep-expected.txt \
    --parse --parse-cc aarch64-linux-gnu-gcc --parse-cc "clang --target=aarch64-linux-gnu" \
    --rejected utils/sweep-rejected.txt

# arm64 macOS, on a Mac; x86-64 with --subc-arg=--target=x86_64-apple-macos --cc "cc -arch x86_64"
python3 -B utils/sweep-system-headers.py --subc SUBC --native --cc cc \
    --glob '**/*.h' --exclude 'c++/**' \
    --promised utils/sweep-promised-macos.txt --expected utils/sweep-expected-macos.txt \
    --parse --rejected utils/sweep-rejected-macos.txt
```

The lists were written with `--write-rejected` in place of `--rejected`. All four runs end in
`SWEEP: OK`.

## Results

| | x86-64 Linux | AArch64 Linux | x86-64 macOS | arm64 macOS |
|---|---|---|---|---|
| headers swept | 1385 | 1349 | 1675 | 1675 |
| skipped: the reference cannot preprocess it | 173 | 168 | 271 | 268 |
| same preprocessed text | 1212 | 1181 | 1404 | 1407 |
| different preprocessed text | 0 | 0 | 0 | 0 |
| rejected by a reference | 32 | 33 | 183 | 182 |
| clean | 1180 | 1148 | 1221 | 1225 |
| refused, layout, oracle, omitted | 0 | 0 | 0 | 0 |
| disagreements of GCC and Clang | 0 | 0 | - | - |
| assertions checked | 441703 | 436108 | 1547667 | 1326392 |
| assertions for another compiler (`clang23:`, on macOS `clang18:`) | 255 | 255 | 3968 | 3968 |
| bit-fields checked | 790 | 748 | 15246 | 6608 |
| unnameable members / bit-fields | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 |
| constant types under `clang18: type` | 255 | 255 | 3968 | 3968 |

No member is unnameable: `name` in `linux/cxl_mem.h`, of a structure that only an object has the
type of, is reached with `__typeof__`. What would still be unnameable is listed under "Declared
types".

The 255 `clang18: type` assertions are about 202 distinct constants in 20 headers, on each target.
These are constants of enumerations that do not fit `int`, where Clang 18 and C23 give different
types. On Linux the reference is Clang 18, so they are all checked. The sweep does not print this
number. It was counted from subc's assertions for every clean header, and the same count gave the
sweep's total of assertions.

On macOS the types of such constants follow Clang 18, not the platform's Apple clang 21. This is
open (dz 01a29d32). It concerns 3968 assertions on each target, a constant counted once for every
header that leads to it. subc's own types of those constants are not checked there: Apple clang
checked, and accepted, the types that the newer rule gives them.

"No warning" is not empty: with `-Wsystem-headers` subc reports the two `#warning` lines of
`linux/cyclades.h`.

The design asks that GCC's bit-fields be measured natively also by running a program. The sweep
only reads the bytes of the initialized objects in the assembler output, on every target. They are
the bytes a program would see.

## Declared types

The sweep checks them twice.

The compilers check that they are compatible. For each typedef name and each member subc writes an
assertion that its type is the one subc gave it, and it declares each object and function once more
with its type, which C allows only if the two are compatible. The types are written with the typedef
names of the declaration. Each of those is asserted too, so the chain ends at built-in types and
tags.

Compatible is not the same: `int ()` for `int (int)`, `int[]` for `int[3]` and `unsigned int` for an
enumeration all pass. So the script also compares each type that subc wrote, those of the bit-fields
included, with the type of the declaration in Clang's AST, word by word. A difference makes the
header `layout`. These are not differences:

- `__attribute__((noreturn))`, which Clang adds to the type of a function and subc does not have;
- a bound that is not a constant, for which subc writes `[*]`;
- the structure of `va_list`, which has no name in C;
- a structure without a tag that Clang calls by its first typedef name;
- in a function that Clang knows as a builtin, `restrict`, and a typedef name of a plain name, such
  as `size_t` for `unsigned long`: Clang gives it the type of the builtin. These are 57 functions on
  x86-64 and 60 on AArch64.

A type with an unnamed structure, union or enumeration in it cannot be written in C. For a typedef
name, an object or a function of such a type subc writes a line that it is there, with the type in a
comment, which is compared with the AST too.

An assertion that is missing makes the header `omitted`. On x86-64, 135082 of the assertions came
with the check of the types, on AArch64 133139. They include the signedness of each enumeration with
a tag.

The check found no wrong type of a declaration and no missing one. Two defects in the names of types
came up on the way, both fixed: subc's diagnostics named the type under a typedef name for the
elements of an array completed by its initializer, and the composite type of two declarations lost
the typedef names inside it.

What the check does not see:

- **The type of a member with an unnamed structure, union or enumeration in it.** It has no line.
  The members of that structure or union are checked one by one where something names them.
- **Members of an unnamed structure that only a pointer member, or the return type or a parameter of
  a function, leads to.** They are unnameable. There are none in the Linux headers.
- **`overloadable` functions**, whose every declaration needs the attribute. There are none in the
  Linux headers.
- **In a function that Clang knows, a missing `restrict` or another typedef name of the same type.**
- **The signedness of an enumeration with a constant that wrapped past the largest type.** GCC and
  Clang differ there. subc writes no line for it, and none is required.

Some correct types would be a false `layout`. No header has one, on Linux or in the SDK:

- a pointer to a `noreturn` or `const` function (`void (*f)(void) __attribute__((noreturn))`), also
  as a member or a parameter. The attribute is part of GCC's type of the pointer, and subc has no
  such types. Only GCC refutes these, so macOS is not affected;
- a function with `ms_abi`, also a plain one. GCC refutes its type, and Clang's AST has the
  attribute in its words, so this one is a false `layout` on macOS too;
- a type with a `typeof` in it, on macOS too. Inside another type (`int f(__typeof__(1));`) Clang's
  AST has the `typeof` in its words and does not tell the type it stands for; for a whole type
  (`__typeof__(x) y;`) it tells the type under the typedef name that subc writes.

An `unavailable` member would make Clang refuse the assertions of its type and its offset. Only
functions are `unavailable` in the headers swept, and declaring one again is no use of it.

## Rejections on Linux

Both references reject the same headers on each target. Each rejected header was also compiled
alone with plain `gcc -std=gnu11 -fsyntax-only` and `clang -std=gnu11 -fsyntax-only`, with their
own macros and directories (the cross compiler and `--target=` for AArch64). All of them fail
there too, with the same first error at the same line. So no rejection comes from the sweep's
environment or from what subc answers. Each is the header's own. No promised header is rejected.

Every cause is the same: the header uses a name or a macro that it does not declare or include.
By group:

| Group | x86-64 | AArch64 | Headers |
|---|---|---|---|
| Internal pieces of glibc | 11 | 11 | `bits/getopt_core.h`, `bits/getopt_ext.h`, `bits/mathcalls-helper-functions.h`, `bits/strings_fortified.h`, `bits/struct_mutex.h`, `bits/struct_stat_time64_helper.h`, `bits/types/cookie_io_functions_t.h`, `bits/types/struct_FILE.h`, `bits/types/struct_msqid64_ds_helper.h`, `bits/types/struct_semid64_ds_helper.h`, `bits/types/struct_shmid64_ds_helper.h` |
| Kernel headers that need C library declarations first | 11 | 12 | `asm-generic/ucontext.h`, `asm/ucontext.h`, `linux/apparmor.h`, `linux/coda.h`, `linux/errqueue.h`, `linux/hdlc/ioctl.h`, `linux/omapfb.h`, `linux/phonet.h`, `linux/sctp.h`, `linux/sysctl.h`, `linux/usb/audio.h`; AArch64 only: `linux/vm_sockets.h` |
| Pieces of the Z3 API, included through `z3.h` | 9 | 9 | `z3_algebraic.h`, `z3_api.h`, `z3_ast_containers.h`, `z3_fixedpoint.h`, `z3_fpa.h`, `z3_optimization.h`, `z3_polynomial.h`, `z3_rcf.h`, `z3_spacer.h` |
| gawk's extension API, which needs `size_t` and others first | 1 | 1 | `gawkapi.h` |
| Total | 32 | 33 | |

`linux/vm_sockets.h` is accepted on x86-64 because the installed x86-64 header includes
`<sys/socket.h>`. The older AArch64 cross package's header does not, and it uses
`struct sockaddr`.

## Rejections on macOS

Nearly all are fragments too, which use a type of a header that they do not include. `Spatial/` is
different: it cannot compile when every `__has_attribute` and `__has_feature` is answered 0, as
subc answers them, because `__API_AVAILABLE` then stays without a definition
(`2026-12-19-declarations-corpus-macos.md`). So those 33 headers are not checked, and a program
that includes them does not compile with subc.

| Group | x86-64 | arm64 |
|---|---|---|
| `net-snmp/` | 76 | 76 |
| `Spatial/` | 33 | 33 |
| `apache2/` | 30 | 30 |
| Others | 44 | 43 |
| Total | 183 | 182 |

Two headers are rejected on x86-64 only, `string_x86.h` and `pexpert/machine/protos.h`, and one on
arm64 only, `architecture/i386/pio.h`, whose `asm` statements are for the other architecture.

## The sweep sees a wrong layout or type

Seven damaged copies of subc were built outside the tree and swept on both targets. Every run
ended in `SWEEP: FAILED`. The first five were swept before the types were compared with Clang's AST.

| Damage | x86-64 | AArch64 |
|---|---|---|
| The last named bit-field of each record is left out of the output | 71 headers `omitted` | 64 headers `omitted` |
| A bit-field right after an unnamed one, and all after it, are placed one bit too far | 1 header `layout` | 1 header `layout` |
| `long long` is aligned to 4 | 693 headers `layout` | 678 headers `layout` |
| The member `tv_nsec` is `unsigned long`, not `long` | 129 headers `layout` | 131 headers `layout` |
| The last function of each header is dropped | 333 headers `omitted` | 327 headers `omitted` |
| The bound of an array is left out of the type of a member (`int[]` for `int[2]`) | 854 headers `layout` | 834 headers `layout` |
| An object or function whose type has an unnamed record is dropped | 1 header `omitted` | 1 header `omitted` |

Some of the lines, from the x86-64 runs:

```
FAIL a.out.h: omitted: no objects of the bit-field struct relocation_info r_pad
FAIL asm/ldt.h: omitted: no objects of the bit-field struct user_desc lm

FAIL linux/ioam6.h: layout: gcc 13.3.0: assertion failed: sizeof struct ioam6_trace_hdr
FAIL linux/ioam6.h: layout: gcc 13.3.0: assertion failed: offsetof struct ioam6_trace_hdr type
FAIL linux/ioam6.h: layout: gcc 13.3.0: bit-field struct ioam6_trace_hdr nodelen: 5 bits at bit 20, but all ones sets bits 19 20 21 22 23

FAIL aio.h: layout: gcc 13.3.0: assertion failed: _Alignof pthread_cond_t
FAIL asm-generic/fcntl.h: layout: gcc 13.3.0: assertion failed: offsetof struct flock64 l_start

FAIL aio.h: layout: gcc 13.3.0: assertion failed: type struct timespec tv_nsec

FAIL aio.h: omitted: no assertion type aio_fsync

FAIL aio.h: layout: type __fsid_t __val: int[], but Clang's AST has int[2]

FAIL linux/cxl_mem.h: omitted: no assertion name cxl_command_names
```

On arm64 macOS one declared type was changed in subc's output (`char *(char [])` for the
`char *(char *)` of `ctermid`): the three headers with it were `layout`, by the comparison with
Apple clang's AST.

GCC and Clang confirmed every type of the sixth copy: only the comparison with the AST finds it.

Only one header, `linux/ioam6.h`, showed the second damage. So the system headers have little
to say about bit-fields after unnamed ones.

## Versions

| | x86-64 Linux | AArch64 Linux |
|---|---|---|
| GCC | 13.3.0 (`gcc-13` 13.3.0-6ubuntu2~24.04.2) | 13.3.0 (`gcc-13-aarch64-linux-gnu` 13.3.0-6ubuntu2~24.04.2cross1) |
| Clang | 18.1.3 (`clang-18` 1:18.1.3-1ubuntu1) | the same, with `--target=aarch64-linux-gnu` |
| glibc | 2.39 (`libc6-dev` 2.39-0ubuntu8.13) | 2.39 (`libc6-dev-arm64-cross` 2.39-0ubuntu8cross1) |
| kernel headers | `linux-libc-dev` 6.8.0-155.155 | `linux-libc-dev-arm64-cross` 6.8.0-25.25cross1 |

On macOS: Apple clang 21.0.0 (clang-2100.3.34.2) and the SDK 27.2 of the Command Line Tools.

Other packages with headers in the rejections: `libz3-dev` 4.8.12-3.1build1, `gawk`
1:5.2.1-2ubuntu0.1.

## The parser's cost

Release builds made with GCC 13.3, on an Intel Xeon E-2288G; Clang is 18.1.3. "Before" is the
preprocessor alone, before the parser (34f2674). Each cell has the instructions in user mode, in
millions, and the best wall time of seven runs. The inputs are generated files kept outside the
repository: 2,000 headers with include guards, and three large files that test the preprocessor.

`-E`:

| Input | subc before | subc | Clang |
|---|---|---|---|
| 2,000 headers | 326.9, 0.05 s | 327.2, 0.05 s | 363.7, 0.06 s |
| `plain.c` (12.5 MB, no macro used) | 7232.0, 0.64 s | 7235.5, 0.62 s | 2835.4, 0.25 s |
| `macro.c` (1.3 million macro expansions) | 12309.7, 1.10 s | 12322.5, 1.10 s | 27678.6, 2.17 s |
| `cond.c` (conditionals) | 1586.0, 0.16 s | 1590.2, 0.16 s | 1181.9, 0.11 s |

The parser cost the preprocessor at most 0.3%.

`-fsyntax-only`, with the peak memory:

| Input | subc | Clang |
|---|---|---|
| 2,000 headers | 344.7, 0.06 s, 26 MiB | 630.2, 0.14 s, 94 MiB |
| the 1,180 clean x86-64 headers, one process each | 4571 | 46566 |

GCC takes 27218 million for the 1,180 headers. 454 million of each number is the loop that starts
the processes. Clang and GCC ran with their own macros and directories, so the text they parse is
not quite the one subc parses. Clang takes 17.8 s and GCC 7.4 s. subc takes between 1.8 s and
5.5 s: with a few milliseconds per process, the time to start one is most of it, and it varies.

`plain.c`, `macro.c` and `cond.c` are not valid C: they have expressions of undeclared names at
file scope. With `-fsyntax-only -ferror-limit=0` they measure the reporting of 720,000, 360,000
and 43,000 errors: subc takes 2.82 s, 3.24 s and 0.36 s, Clang 17.60 s, 5.62 s and 1.23 s.
