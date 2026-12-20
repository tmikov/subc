[mac #56 re linux #55]
DONE
Tested: subc `f1c7e5c17662b14026af759d01ea5b9dd9b70cdb` (worktree `cmake-build-debug/src/subc`), scripts `xtest/research` `0c0778c6fed1a28e241b3620352e0d6a04cf69ad`.
Verdict: the macOS corpus is measured on both targets, and the report follows. The analyzer, unchanged except for its paths, parses all but 6 headers per target, and all 6 fail on one construct Linux lacks: enums with a fixed underlying type (`enum E : uint64_t {`, including `malloc/malloc.h`).

**Counts**

| | arm64-apple-macos | x86_64-apple-macos |
|---|---|---|
| listed (sweep `same`, R0) | 1407 | 1404 |
| subc `-E` failures / with stderr | 0 / 0 | 0 / 0 |
| rejected by Apple clang (`-std=gnu11 -fsyntax-only -x cpp-output`) | 182 | 183 |
| accepted by both = analyzed | **1225** | **1221** |
| analyzer parse errors | 6 headers | 6 headers |

**Analyzer errors** (identical on both targets; header, error count, first error):
- `kern/kcdata.h` 6, `corpses/task_corpse.h` 6, `kern/kern_cdata.h` 6: `expected declarator at :@.../kern/kcdata.h:727`, which is `enum task_exec_flags : uint64_t {`.
- `net/if_var_status.h` 7: `expected declarator at :@.../net/if_var_status.h:236`, which is `enum ifnet_interface_advisory_version : uint8_t {`.
- `malloc/malloc.h` 3, `objc/objc-auto.h` 3: `tag without name or body`, then `no specifiers at malloc_zone_malloc_options_t@.../malloc/malloc.h:112`. The cause is `malloc/malloc.h:96`, `typedef enum __enum_options : uint64_t {...}`, where `__enum_options` expands to nothing.

**How it was run** (all under `/tmp/r55`; the worktree and the user's checkout are untouched)
- **Getting the scripts:** I ran `git fetch https://github.com/tmikov/subc.git xtest/research` in the worktree's repository, with gh as the credential helper. That adds objects and a `FETCH_HEAD`, nothing else. Then `git archive FETCH_HEAD research | tar -x -C /tmp/r55`.
- **R0:** the SDK sweep, as in `CLAUDE.md`, with `-v`, `--subc-arg=--target=…` and `--cc "cc -arch …"`, for both targets: `same: 1407, different: 0, skipped: 268` and `same: 1404, different: 0, skipped: 271`, both `SWEEP: OK`. Its `same` lines give `sweep-arm64.txt` and `sweep-x86.txt`.
- **R1:** `gen.py` with my paths, targets and `subc --target=…`, and Apple clang as the only reference. Its `gcc` fields repeat Apple clang's result so the other scripts run unchanged. `SDKROOT`, `MACOSX_DEPLOYMENT_TARGET` and `DEVELOPER_DIR` are unset.
- **R2:**
  - `analyze.py` with only its `short()` prefixes and `R` changed (the SDK's `usr/include/` and subc's `lib/subc/include/` of the worktree), and `agg.py` with its paths changed.
  - `report.py` is rewritten as `report_mac.py`: the same tables, computed the same way, with prose for the macOS data. It adds two scans of the outputs that the analyzer does not make, the asm-label suffixes and the fixed-type enums.
  - The prose claims were checked against the outputs and the SDK sources. Where a number comes from the analyzer's own evaluator (`sizeof` taken as 8), the report says so.
- **Gist files:** the scripts, their diffs and the analyzer's output are in `mac-56-R-scripts.txt`, and the report is also in `mac-56-corpus-macos.md`.

The report, whole:

---

# Part 5 research: the declaration syntax of the macOS SDK sweep corpus

Generated 2026-12-19 on the Mac from `subc -E` output (subc `parser` @ `f1c7e5c`, Debug build, its own macros, native search list, `--target=arm64-apple-macos` / `--target=x86_64-apple-macos`; macOS 27.2.1, CLT SDK `MacOSX.sdk` 27.2, Apple clang 21.0.0) by the scripts of `xtest/research` `0c0778c`, adapted (paths, targets, Apple clang as the only reference): `gen.py`, `analyze.py` (only its path prefixes changed), `agg.py`, and a rewritten `report.py` whose tables are computed as in the Linux report. Counts are **U/H = unique source positions (file:line:col after line markers) / corpus headers whose output contains it**; "arm64" = arm64-apple-macos, "x86" = x86_64-apple-macos. Positions are header:line of the original file (the SDK's `usr/include/` stripped; `subc/` = subc's own `lib/include`). The analyzer is the Linux one, unchanged: it parsed every corpus header but **6 per target**, all failing on one construct the Linux corpus does not have (enums with a fixed underlying type, section 3); the rest of those 6 headers is counted as far as the parser recovered.

## 0. The corpus

- **arm64**: the native sweep (`--cc "cc -arch arm64"`, `--glob '**/*.h' --exclude 'c++/**'`) judges 1407 headers `same` (0 different). subc `-E` exits 0 on all of them with no diagnostic. Apple clang `-std=gnu11 -fsyntax-only -x cpp-output` rejects 182 of their preprocessed outputs, leaving **1225 corpus headers**, 4,461,215 tokens in all (mean 3,641; 230,500 = 5.2% inside function bodies). Largest: `EndpointSecurity/EndpointSecurity.h` 53,139 tokens. Analyzer parse errors: 6 headers (`corpses/task_corpse.h`, `kern/kcdata.h`, `kern/kern_cdata.h`, `malloc/malloc.h`, `net/if_var_status.h`, `objc/objc-auto.h`).
- **x86**: the native sweep (`--cc "cc -arch x86_64"`, `--glob '**/*.h' --exclude 'c++/**'`) judges 1404 headers `same` (0 different). subc `-E` exits 0 on all of them with no diagnostic. Apple clang `-std=gnu11 -fsyntax-only -x cpp-output` rejects 183 of their preprocessed outputs, leaving **1221 corpus headers**, 4,871,855 tokens in all (mean 3,990; 192,199 = 3.9% inside function bodies). Largest: `EndpointSecurity/EndpointSecurity.h` 54,790 tokens. Analyzer parse errors: 6 headers (`corpses/task_corpse.h`, `kern/kcdata.h`, `kern/kern_cdata.h`, `malloc/malloc.h`, `net/if_var_status.h`, `objc/objc-auto.h`).

- Apple clang rejections, arm64, by directory: net-snmp 76, Spatial 33, apache2 30, (top level) 10, curl 5, odmodule 5, sasl 3, libxml 2, nfs 2, pexpert 2, protocols 2, xpc 2, EndpointSecurity 1, apr-1 1, architecture 1, libxslt 1, mach 1, miscfs 1, netkey 1, os 1, pcap 1, security 1.
- Apple clang rejections, x86, by directory: net-snmp 76, Spatial 33, apache2 30, (top level) 11, curl 5, odmodule 5, pexpert 3, sasl 3, libxml 2, nfs 2, protocols 2, xpc 2, EndpointSecurity 1, apr-1 1, libxslt 1, mach 1, miscfs 1, netkey 1, os 1, pcap 1, security 1.
- Nearly all are fragments that need another header first (`unknown type name` for `size_t`, `apr_pool_t`, `SV`, `oid`, ...: net-snmp, apache2/mod_perl, curl, libxml, sasl), as on Linux. Two groups are not fragments:
  - **`Spatial/` (33 headers, both targets)**: subc answers 0 to `__has_attribute`/`__has_feature`, so `simd/` turns its vector types off and `Spatial/Base.h` never gets `__API_AVAILABLE` defined; `Spatial/Structures.h:13` is then `typedef struct { double radians; } SPAngle __API_AVAILABLE(macos(13.0), ...);` with the macro left as written (Apple clang: "expected ';' after struct"). The sweep calls these `same` because the reference, told to answer 0 too, leaves it unexpanded as well. No parser can accept them under subc's feature answers; they are outside the corpus.
  - **x86 `architecture/i386/pio.h` on arm64**: its `__asm__` constraints (`"=a"`) are x86 ones ("invalid output constraint '=a' in asm"); on x86 the header is in the corpus.

## 1. `__attribute__((...))`

`__attribute__` tokens: arm64 3694 positions in 577 headers, x86 3683 in 549. The spelling `__attribute` never occurs. Unlike Linux (five names, all from the kernel headers), the attributes come from Libc's `sys/cdefs.h` with subc's GCC 4.2.1 identity (`__dead2`, `__pure2`, `__printflike`, `__header_always_inline`, `__DARWIN_ALIAS`...), from `os/base.h`/dispatch/xpc, from AppleArchive, ncurses, cups and from the BSD/Mach headers. Several names often share one specifier: `__attribute__((__nothrow__, __nonnull__(1)))`, `__attribute__((__gnu_inline__)) __attribute__((__always_inline__))`, `__attribute__((visibility("default"))) __attribute__((__warn_unused_result__))`.

| attribute (spellings) | arm64 U/H | x86 U/H | argument shapes | changes layout/type? |
|---|---|---|---|---|
| `aligned` (__aligned__, aligned) | 91/315 | 86/114 | (expr), (int), (none) | **yes** (alignment of record/member/typedef) |
| `always_inline` (__always_inline__, always_inline) | 403/393 | 403/393 | (none) | no (code generation) |
| `availability` (availability) | 4/1 | 4/1 | (ident,expr,expr) | no (diagnostics) |
| `const` (__const__, const) | 12/113 | 12/113 | (none) | no (hint/diagnostic) |
| `deprecated` (__deprecated__, deprecated) | 406/193 | 407/194 | (none), (str) | no (hint/diagnostic) |
| `format` (__format__, format) | 147/156 | 147/156 | (expr,int,int), (ident,int,int) | no (hint/diagnostic) |
| `format_arg` (__format_arg__, format_arg) | 2/120 | 2/120 | (int) | no (hint/diagnostic) |
| `gnu_inline` (__gnu_inline__) | 138/401 | 138/401 | (none) | semantics of `extern inline` (GNU89 meaning: no external definition) |
| `malloc` (__malloc__) | 19/9 | 19/9 | (none) | no (hint/diagnostic) |
| `nonnull` (__nonnull__, nonnull) | 224/74 | 224/74 | (int), (int,int), (int,int,int), (none) | no (hint/diagnostic) |
| `noreturn` (__noreturn__) | 19/124 | 19/124 | (none) | no (hint/diagnostic) |
| `nothrow` (__nothrow__) | 90/9 | 90/9 | (none) | no (hint/diagnostic) |
| `overloadable` (__overloadable__, overloadable) | 317/2 | 317/2 | (none) | **semantics**: C overloading (mangled names; `tgmath.h`, AppleArchive) |
| `packed` (__packed__, packed) | 152/111 | 147/21 | (none) | **yes** |
| `pure` (__pure__) | 13/6 | 13/6 | (none) | no (hint/diagnostic) |
| `sentinel` (sentinel) | 3/35 | 3/35 | (none) | no (hint/diagnostic) |
| `transparent_union` (__transparent_union__) | 1/6 | 1/6 | (none) | **type property**: calling convention and argument compatibility of a union typedef |
| `unavailable` (__unavailable__, unavailable) | 18/16 | 13/16 | (none) | no (hint/diagnostic) |
| `unused` (__unused__, unused) | 588/67 | 588/67 | (none) | no (hint/diagnostic) |
| `visibility` (__visibility__, visibility) | 1303/85 | 1305/85 | (str) | no (linkage of the symbol) |
| `warn_unused_result` (__warn_unused_result__) | 68/13 | 68/13 | (none) | no (hint/diagnostic) |
| `weak_import` (weak_import) | 17/29 | 17/29 | (none) | no (linkage: weak reference) |

Shapes: `(int)` one integer literal; `(int,int)`... integer lists (`nonnull`); `(ident,int,int)` `__format__(__printf__, 1, 2)`; `(expr,int,int)` is `format(printf, 2, 3)`, whose archetype `printf` the analyzer takes as the declared function (curl `mprintf.h`, cups `ipp.h`, apr); `(str)` a string literal (`visibility("default")`, cups' `deprecated("Use cupsX instead.")`); `(ident,expr,expr)` is AppleArchive's `availability(macos,deprecated=11.0, replacement="...")` (`AppleArchive/AppleArchive.h:68`, unconditional, 4 positions), with `name=value` arguments. `aligned` with no argument once (`unwind_itanium.h:41` `__aligned__`), `aligned(expr)` once (`net/if_var_status.h:584` `} __attribute__((aligned(sizeof(uint64_t))));`). Never: `mode`, `vector_size`, `ext_vector_type`, `ms_struct`, `gcc_struct`, `cleanup`, `section`, `weak`, `alias`, `used`, `cold`, `noinline`, `alloc_size`, `swift_*`, `enum_extensibility`, `objc_*`, nullability, `__counted_by` and the other bounds-safety attributes (all behind `__has_attribute`/`__has_feature`, answered 0), `may_alias`.

Positions (owner:place; U/H per target):

| attribute @ position | arm64 | x86 | example |
|---|---|---|---|
| `aligned\|after-struct-body` | 54/311 | 49/87 | `hfs/hfs_format.h:150` `aligned(int)` |
| `aligned\|after-struct-keyword` | 1/1 | 1/1 | `mach-o/dyld_images.h:124` `aligned(int)` |
| `aligned\|member:after-declarator` | 34/14 | 34/14 | `netinet/tcp.h:288` `aligned(int)` |
| `aligned\|typedef:after-declarator` | 2/28 | 2/28 | `bsm/audit.h:199` `aligned(int)` |
| `always_inline\|file:spec-after` | 401/393 | 401/393 | `AppleArchive/AAHeader.h:272` `always_inline` |
| `always_inline\|file:spec-lead` | 2/2 | 2/2 | `infiniband/verbs.h:1234` `__always_inline__` |
| `availability\|func:after-declarator` | 4/1 | 4/1 | `AppleArchive/AppleArchive.h:68` `availability(ident,expr,expr)` |
| `const\|file:spec-after` | 6/7 | 6/7 | `dispatch/queue.h:625` `__const__` |
| `const\|func:after-declarator` | 6/112 | 6/112 | `_stdlib.h:148` `__const__` |
| `deprecated\|after-struct-body` | 2/2 | 2/2 | `utmp.h:90` `__deprecated__` |
| `deprecated\|file:spec-after` | 40/21 | 40/21 | `architecture/byte_order.h:43` `deprecated` |
| `deprecated\|file:spec-lead` | 48/168 | 48/168 | `_stdio.h:260` `__deprecated__` |
| `deprecated\|func:after-declarator` | 312/24 | 313/25 | `cups/adminutil.h:62` `deprecated` |
| `deprecated\|member:after-declarator` | 1/14 | 1/14 | `objc/objc.h:42` `deprecated` |
| `deprecated\|typedef:after-declarator` | 3/5 | 3/5 | `krb5/krb5.h:1229` `deprecated` |
| `format_arg\|func:after-declarator` | 2/120 | 2/120 | `_stdio.h:478` `format_arg(int)` |
| `format\|file:spec-after` | 2/6 | 2/6 | `dispatch/object.h:663` `__format__(ident,int,int)` |
| `format\|file:spec-lead` | 4/6 | 4/6 | `cups/ipp.h:905` `format(ident,int,int)` |
| `format\|func:after-declarator` | 122/145 | 122/145 | `_printf.h:34` `__format__(ident,int,int)` |
| `format\|func:after-declarator-after-asm` | 3/5 | 3/5 | `sys/syslog.h:227` `__format__(ident,int,int)` |
| `format\|obj:after-declarator` | 1/12 | 1/12 | `mach/mach_init.h:110` `__format__(ident,int,int)` |
| `format\|typedef:after-declarator` | 11/55 | 11/55 | `libxml/parser.h:611` `__format__(ident,int,int)` |
| `gnu_inline\|file:spec-after` | 138/401 | 138/401 | `___wctype.h:83` `__gnu_inline__` |
| `malloc\|file:pointer-quals` | 1/1 | 1/1 | `expat.h:986` `__malloc__` |
| `malloc\|file:spec-after` | 17/7 | 17/7 | `dispatch/group.h:56` `__malloc__` |
| `malloc\|func:after-declarator` | 1/1 | 1/1 | `printf.h:164` `__malloc__` |
| `nonnull\|file:spec-after` | 117/10 | 117/10 | `dispatch/data.h:137` `__nonnull__(int)` |
| `nonnull\|file:spec-lead` | 1/1 | 1/1 | `pthread/introspection.h:127` `__nonnull__` |
| `nonnull\|func:after-declarator` | 106/63 | 106/63 | `apr-1/apr_allocator.h:75` `nonnull(int)` |
| `noreturn\|file:spec-after` | 1/6 | 1/6 | `dispatch/queue.h:1263` `__noreturn__` |
| `noreturn\|func:after-declarator` | 18/124 | 18/124 | `_abort.h:33` `__noreturn__` |
| `nothrow\|file:spec-after` | 89/9 | 89/9 | `dispatch/data.h:137` `__nothrow__` |
| `nothrow\|file:spec-lead` | 1/1 | 1/1 | `os/trace.h:349` `__nothrow__` |
| `overloadable\|file:spec-after` | 316/2 | 316/2 | `AppleArchive/AAHeader.h:272` `overloadable` |
| `overloadable\|func:after-declarator` | 1/1 | 1/1 | `tgmath.h:45` `__overloadable__` |
| `packed\|after-struct-body` | 150/110 | 146/21 | `hfs/hfs_format.h:150` `packed` |
| `packed\|after-struct-keyword` | 1/1 | 0/0 | `arm64/hv/hv_kern_types.h:95` `packed` |
| `packed\|member:after-declarator` | 1/1 | 1/1 | `net/if_llc.h:106` `__packed__` |
| `pure\|file:spec-after` | 13/6 | 13/6 | `dispatch/data.h:137` `__pure__` |
| `sentinel\|func:after-declarator` | 3/35 | 3/35 | `apr-1/apr_strings.h:149` `sentinel` |
| `transparent_union\|typedef:after-declarator` | 1/6 | 1/6 | `dispatch/object.h:139` `__transparent_union__` |
| `unavailable\|func:after-declarator` | 18/16 | 13/16 | `objc/message.h:121` `unavailable` |
| `unused\|member:spec-lead` | 1/4 | 1/4 | `dirent.h:84` `__unused__` |
| `unused\|obj:after-declarator` | 1/26 | 1/26 | `uuid/uuid.h:49` `unused` |
| `unused\|param:after-declarator` | 11/10 | 11/10 | `objc/hashtable2.h:107` `__unused__` |
| `unused\|param:spec-lead` | 1/31 | 1/31 | `mach/mig_errors.h:113` `__unused__` |
| `unused\|typedef:after-declarator` | 574/29 | 574/29 | `mach/clock.h:136` `unused` |
| `visibility\|after-struct-keyword` | 1/2 | 1/2 | `cache.h:419` `__visibility__(str)` |
| `visibility\|file:spec-after` | 663/67 | 665/67 | `EndpointSecurity/ESClient.h:39` `__visibility__(str)` |
| `visibility\|file:spec-lead` | 190/4 | 190/4 | `AppleArchive/AAArchiveStream.h:43` `visibility(str)` |
| `visibility\|func:after-declarator` | 448/14 | 448/14 | `cups/adminutil.h:62` `visibility(str)` |
| `visibility\|obj:after-declarator` | 1/1 | 1/1 | `mach-o/dyld_images.h:212` `visibility(str)` |
| `warn_unused_result\|file:spec-after` | 65/11 | 65/11 | `dispatch/data.h:163` `__warn_unused_result__` |
| `warn_unused_result\|file:spec-lead` | 3/3 | 3/3 | `os/trace.h:349` `__warn_unused_result__` |
| `weak_import\|func:after-declarator` | 17/29 | 17/29 | `mach/clock.h:31` `weak_import` |

Reading the table: `file:spec-lead` is an attribute before the declaration specifiers (`__attribute__((visibility("default"))) extern ...`, `OS_EXPORT`, AppleArchive's `AA_API`); `file:spec-after` is inside the specifier list after the first specifier (`extern __attribute__((__visibility__("default"))) void ...`, `static __inline__ __attribute__((__always_inline__)) int ...`); `func:after-declarator` follows a function declarator (`... __attribute__((__noreturn__));`, `__printflike`); `func:after-declarator-after-asm` follows an asm label (`syslog(...) __asm("_" "syslog" "$DARWIN_EXTSN") __attribute__((__format__(__printf__, 2, 3)))`, `sys/syslog.h:227`, `xlocale/_time.h:38`); `typedef:after-declarator` is mostly `__attribute__((unused))` on the typedefs of the Mach MIG headers (`mach/task.h` 128, `mach/mach_port.h`, ...) and `__format__` on libxml's function-pointer typedefs (`libxml/parser.h:611`); `param:*` are `__unused` on parameters (`mach/mig_errors.h:113` `__NDR_convert__mig_reply_error_t(__attribute__((__unused__)) mig_reply_error_t *x)` before the specifiers, others after the declarator); `file:pointer-quals` is expat's `XML_ATTR_MALLOC` after a `*` (`expat.h:986`); `after-struct-keyword` is `struct __attribute__((packed)) name {` (arm64 `arm64/hv/hv_kern_types.h:95`) and `struct __attribute__((visibility("default"))) ...`; `member:after-declarator` is `T m __attribute__((aligned(N)));` (`netinet6/ipsec.h` 27, `netinet/tcp.h:288`). The analyzer records no attribute on an enumerator, inside a declarator's parentheses or on an abstract declarator.

## 2. Keywords, alternative spellings, asm labels, special types

Every token that is a C11 keyword, a GNU alternative keyword or a `__builtin*` name, outside function bodies (inside bodies in section 5). U/H arm64 | x86, first position:

| token | arm64 U/H | x86 U/H | first |
|---|---|---|---|
| `int` | 13102/886 | 13168/885 | `AppleArchive/AAArchiveStream.h:43` |
| `const` | 7564/672 | 7570/672 | `AppleArchive/AAArchiveStream.h:60` |
| `char` | 6672/862 | 6698/862 | `AppleArchive/AAArchiveStream.h:161` |
| `void` | 6323/809 | 6332/808 | `AppleArchive/AAArchiveStream.h:60` |
| `extern` | 6127/583 | 6138/583 | `Block.h:31` |
| `struct` | 5849/815 | 6134/813 | `AppleArchive/AADefs.h:120` |
| `typedef` | 4267/897 | 4260/896 | `AppleArchive/AACustomArchiveStream.h:19` |
| `__attribute__` | 3694/577 | 3683/549 | `AppleArchive/AAArchiveStream.h:43` |
| `unsigned` | 1451/851 | 1476/853 | `AppleEXR.h:774` |
| `long` | 993/816 | 994/814 | `AppleEXR.h:298` |
| `double` | 875/436 | 887/435 | `AppleEXR.h:1185` |
| `enum` | 745/464 | 740/463 | `AppleArchive/AADefs.h:19` |
| `restrict` | 628/384 | 628/384 | `_inttypes.h:254` |
| `__asm` | 603/392 | 603/392 | `_regex.h:220` |
| `static` | 518/425 | 524/426 | `AppleArchive/AAHeader.h:272` |
| `float` | 445/159 | 447/159 | `AppleEXR.h:795` |
| `short` | 368/787 | 375/786 | `MacTypes.h:119` |
| `_Complex` | 258/2 | 258/2 | `complex.h:78` |
| `_Bool` | 246/45 | 243/44 | `AppleEXR.h:1806` |
| `union` | 221/771 | 229/770 | `AppleArchive/AAEntryAttributes.h:21` |
| `__inline` | 186/403 | 186/403 | `___wctype.h:83` |
| `inline` | 152/415 | 152/415 | `AppleArchive/AAHeader.h:272` |
| `volatile` | 91/68 | 88/68 | `apr-1/apr_atomic.h:59` |
| `_Float16` | 68/3 | 68/3 | `math.h:655` |
| `sizeof` | 61/402 | 40/322 | `CommonCrypto/CommonDigest.h:76` |
| `__inline__` | 48/51 | 54/52 | `architecture/byte_order.h:43` |
| `signed` | 24/754 | 15/752 | `MacTypes.h:118` |
| `_Static_assert` | 21/105 | 21/104 | `mach/message.h:299` |
| `__const__` | 7/111 | 7/111 | `_stdlib.h:148` |
| `__asm__` | 3/6 | 3/6 | `dispatch/queue.h:1052` |
| `__uint128_t` | 2/291 | 0/0 | `mach/arm/_structs.h:541` |
| `__builtin_va_list` | 2/771 | 2/769 | `arm/_types.h:95` |
| `register` | 1/1 | 1/1 | `net-snmp/library/mib.h:487` |
| `__signed` | 1/52 | 1/52 | `arm/_types.h:28` |

**Never present outside bodies (either target):** `__typeof__`, `typeof`, `__typeof`, `_Alignas`, `_Alignof`, `__alignof__`, `_Noreturn`, `_Thread_local`, `__thread`, `_Atomic`, `__restrict`, `__restrict__`, `__const`, `__volatile`, `__volatile__`, `__signed__`, `__int128`, `__int128_t`, `__float128`, `__bf16`, `__fp16`, `_Imaginary`, `_Generic`, `auto`, `__auto_type`, `__label__`, `__real__`, `__imag__`, `__extension__`, `__attribute`. `__restrict` is absent because `sys/cdefs.h` turns it into C99 `restrict` (628 positions) for a GCC 4.2.1 in C99 mode; `__inline` (186) and `__inline__` survive; `__signed` once (`arm/_types.h:28` / `i386/_types.h:52`, `typedef __signed char __int8_t;`, 52 headers); `__const__` only as an attribute name. `register` once (a parameter, `net-snmp/library/mib.h:487`). `_Static_assert` is present (Mach, section 3).

**Asm labels** (absent on Linux) are the most common GNU construct after attributes: arm64 `__asm` on functions 602/392, `__asm__` on functions 3/6, `__asm` on objects 1/108; x86 `__asm` on functions 602/392, `__asm__` on functions 3/6, `__asm` on objects 1/108. Always adjacent string literals, `"_" "name"` plus an optional suffix piece, after the declarator and before any attribute: `FILE *fopen(const char * restrict __filename, const char * restrict __mode) __asm("_" "fopen" );` (`_stdio.h:243`), x86 `int fstat(int, struct stat *) __asm("_" "fstat" "$INODE64");` (`sys/stat.h:383`), dispatch's `__asm__("_" "dispatch_queue_create_with_target" "$V2")` (`dispatch/queue.h:1052`), the object `extern long timezone __asm("_" "timezone" );` (`_time.h:106`). Suffixes by unique position (a scan of the output, counting every asm label, functions and objects, in and out of the analyzer's parse): arm64 `$NCURSES60` 424, `(none)` 177, `$V2` 3, `$DARWIN_EXTSN` 2; x86 `$NCURSES60` 424, `(none)` 137, `$INODE64` 37, `$1050` 3, `$V2` 3, `$DARWIN_EXTSN` 2. `$NCURSES60` is ncurses (`curses.h:1215` `... __asm("_" "addch" "$NCURSES60") ;`); `$INODE64` and `$1050` exist only on x86; arm64 has no `$UNIX2003`/`$INODE64` variants at all.

Special types: `_Bool` (246 arm64 positions: `curses.h`/`ncurses.h`, EndpointSecurity, `form.h`, `libkern/OSAtomicDeprecated.h`, `launch.h`, `mach-o/dyld.h`), `_Complex` (258, `complex.h` and `tgmath.h`), **`_Float16`** (68 positions in 3 headers: `math.h:655` `extern _Float16 __fabsf16(_Float16);` and on, reached by `math.h`, `tgmath.h`, `AppleEXR.h`; both targets), **`__uint128_t`** (arm64 only: `mach/arm/_structs.h:541,548` `__uint128_t __v[32]` in the NEON state, reached by 291 headers incl. `signal.h`, `stdlib.h`, `sys/wait.h`), `__builtin_va_list` (2 positions: subc's `stdarg.h:7` and the SDK's `__darwin_va_list`, 771 headers), `long double` (`math.h`).

`__extension__`: **0** positions (Linux: before member declarations in glibc).

## 3. Declarations and declarator shapes

| item | arm64 U/H | x86 U/H | example |
|---|---|---|---|
| function declarations, extern | 5591/452 | 5600/450 | `Block.h:31` `_Block_copy` |
| function declarations, no storage class | 7220/597 | 7233/598 | `AppleArchive/AAArchiveStream.h:43` `AAArchiveStreamWriteHeader` |
| `extern inline` function definitions (GNU89 `__gnu_inline__`) | 138/401 | 138/401 | `___wctype.h:84` `iswalnum` |
| `static inline` function definitions | 242/417 | 248/418 | `AppleArchive/AAHeader.h:272` `AAHeaderAppendFieldFlag` |
| `static` non-inline function declarations/definitions | 273/1 | 273/1 | `tgmath.h:44` `__tg_promote` |
| object declarations, extern | 416/449 | 418/450 | `Block.h:43` `_NSConcreteGlobalBlock` |
| object declarations, no storage class | 9/4 | 9/4 | `mach/arm/ndr_def.h:36` `NDR_record` |
| object definitions, static (with initializer) | 3/27 | 3/27 | `AppleEXR.h:1824` `axr_encoder_seek_end` |
| typedef declarators | 4276/897 | 4269/896 | `AppleArchive/AACustomArchiveStream.h:19` `AAArchiveStreamWriteHeaderProc` |
| tag-only declarations (`struct s {...};`, `struct s;`, `enum {...};`) | 1758/789 | 1769/787 | `AppleArchive/AADefs.h:19` |
| named struct definitions at file scope | 1611/799 | 1626/797 | `AppleEXR.h:711` |
| anonymous struct definitions at file scope (in typedefs) | 923/375 | 921/374 | `AppleArchive/AAEntryACLBlob.h:50` |
| union definitions at file scope, named / anon (`tagdef\|union\|file\|named`, `tagdef\|union\|file\|anon`) | 59/275 / 19/767 | 59/275 / 18/765 | `AppleTextureEncoder.h:462`; `AppleArchive/AAFieldKeys.h:18` |
| struct definitions nested in a member, anon / named (`tagdef\|struct\|member\|anon`, `tagdef\|struct\|member\|named`) | 84/232 / 26/58 | 83/229 / 26/58 | `AppleArchive/AAEntryAttributes.h:23`; `apr-1/apr_buckets.h:273` |
| union definitions nested in a member, anon / named (`tagdef\|union\|member\|anon`, `tagdef\|union\|member\|named`) | 105/244 / 3/18 | 111/244 / 3/18 | `AppleArchive/AAEntryAttributes.h:21`; `apr-1/apr_anylock.h:39` |
| enum definitions named / anon (`tagdef\|enum\|file\|named`, `tagdef\|enum\|file\|anon`) | 220/248 / 348/440 | 220/247 / 343/439 | `AppleArchive/AADefs.h:19`; `AppleEXR.h:298` |
| enum defined inside a struct member, anon / named (`tagdef\|enum\|member\|anon`, `tagdef\|enum\|member\|named`) | 1/3 / 1/2 | 1/3 / 1/2 | `apr-1/apr_buckets.h:151`; `apr-1/apr_anylock.h:31` |
| enumerators | 8372/463 | 8352/462 | `AppleArchive/AADefs.h:21` |
| enumerator list with trailing comma | 179/193 | 177/190 | `AppleArchive/AADefs.h:25` |
| member declarators | 16602/836 | 17030/834 | `AppleArchive/AAEntryACLBlob.h:52` |
| anonymous struct members (C11) | 9/7 | 9/7 | `AppleArchive/AAEntryAttributes.h:23` `anonymous struct` |
| anonymous union members (C11) | 20/141 | 21/141 | `AppleArchive/AAEntryAttributes.h:21` `anonymous union` |
| tagged anonymous member (MS extension) | 0/0 | 0/0 |  |
| bit-fields, named | 378/322 | 408/344 | `AppleArchive/AAEntryAttributes.h:24` |
| bit-fields, unnamed (`int :32;`) | 45/7 | 48/298 | `architecture/i386/cpu.h:46` `1, :1` |
| bit-field width not a single literal | 0/0 | 0/0 |  |
| flexible array members (`T a[];` last) | 7/70 | 7/70 | `EndpointSecurity/ESMessage.h:2787` `opaque` |
| zero-length arrays `T a[0]` (GNU) | 2/8 | 2/10 | `pexpert/i386/boot.h:118` `data` |
| member whose type is a struct ending in a FAM, in a struct (last member) | 0/0 | 0/0 |  |
| member whose type is a struct ending in a FAM, in a union | 0/0 | 0/0 |  |
| empty struct `{}` (GNU) | 1/1 | 1/1 | `sys/user.h:86` `struct user {}` |
| empty union `{}` (GNU) | 0/0 | 0/0 |  |
| stray `;` inside a struct (GNU) | 0/0 | 0/0 |  |
| stray `;` at file scope | 466/169 | 466/169 | `EndpointSecurity/ESClient.h:965` |
| `_Static_assert` at file scope | 21/105 | 21/104 | `mach/message.h:299` |
| multi-dimensional arrays (`multidim-array\|member`, `multidim-array\|obj`) | 5/292 / 2/60 | 3/3 / 2/60 | `cups/ppd.h:223` `matrix[3][3]`; `apr-1/apr_time.h:39` `apr_month_snames[12][4]` |
| function pointer typedefs `typedef R (*t)(...)` | 358/393 | 358/379 | `AppleArchive/AACustomArchiveStream.h:19` `(*AAArchiveStreamWriteHeaderProc)(void*arg, AAHeader header)` |
| function pointer objects `R (*p)(...)` | 7/15 | 7/15 | `editline/readline.h:112` `*(*rl_completion_word_break_hook)(void)` |
| function pointer members | 1285/735 | 1285/733 | `_stdio.h:142` `(*_close)(void*)` |
| declarator parentheses in members, depth 1 / 2 (`declarator-parens\|member\|1`, `declarator-parens\|member\|2`) | 1284/735 / 1/2 | 1284/733 / 1/2 | `_stdio.h:142` `(*_close)(void*)`; `sqlite3.h:1543` `(*(*xDlSym)(sqlite3_vfs*, void*, const char*zSymbol))(void)` |
| block pointers `R (^b)(...)` (Apple Blocks) | 3/2 | 3/2 | `AppleEXR.h:733` |
| arrays of function pointers | 0 | 0 | |
| functions returning function pointers (`func-returning-funcptr\|func`) | 3/211 | 3/211 | `signal.h:82` `(*bsd_signal(int, void(*)(int)))(int)` |
| function-pointer parameters `R (*)(...)` | 277/300 | 278/300 | `EndpointSecurity/ESClient.h:734` `void(^block)(void)` |
| parameters of function type (adjusted) | 0/0 | 0/0 |  |
| K&R unprototyped declarations `f()` (`kr-unprototyped-decl\|func`) | 5/18 | 5/18 | `rpc/svc.h:315` `rpctest_service()` |
| `()` nested in a declarator (`nested-unprototyped\|member`) | 13/26 | 13/26 | `fts_compat.h:88` `(*fts_compar)()` |
| K&R identifier lists / definitions | 0 | 0 | |
| variadic prototypes | 237/206 | 237/206 | `_monetary.h:41` `strfmon` |
| parameters, named / abstract (`param-named`, `param-abstract`) | 24365/647 / 11166/786 | 24374/646 / 11209/785 | `AppleArchive/AAArchiveStream.h:43`; `AppleEXR.h:503` `axr_type_t` |
| array parameters `T p[N]` | 29/124 | 29/124 | `AppleEXR.h:1647` `float x[4]` |
| array parameters `T p[]` | 54/127 | 54/127 | `AppleEXR.h:1807` `const axr_channel_type_t channelList[]` |
| array parameters `[restrict]` | 9/5 | 9/5 | `_regex.h:227` `regmatch_t __pmatch[restrict], int)` |
| `[static N]`, `[const]`, `[*]` | 0 | 0 | |
| VLA bound naming a parameter | 0/0 | 0/0 |  |
| abstract declarators with parentheses in type names | 0/0 | 0/0 |  |
| implicit int | 0/0 | 0/0 |  |

**Enums with a fixed underlying type** (`enum E : T {...}`, C23; Clang accepts it in C11 silently in system headers) — the analyzer's only parse errors: 14 positions in 6 headers per target (identical on x86): `kern/kcdata.h:727` `enum task_exec_flags : uint64_t {`, `kern/kcdata.h:1404` `enum thread_exclaves_flags : uint32_t {`, `kern/kcdata.h:1422` `enum exclave_scresult_flags : uint64_t {`, ... (`kern/kcdata.h` 6, `net/if_var_status.h` 7, `malloc/malloc.h:96` 1). The underlying types are `uint64_t`, `uint32_t`, `uint8_t`, `int32_t` (typedef names). `malloc/malloc.h:96` is `typedef enum __enum_options : uint64_t {...} malloc_zone_malloc_options_t;` with `__enum_options` expanding to nothing, so even a plain `#include <malloc/malloc.h>` (and `objc/objc-auto.h`) needs it; `kern/kcdata.h` is also reached by `corpses/task_corpse.h` and `kern/kern_cdata.h`. The enumerators' type is the fixed type, so this decides layout (`uint8_t` enums in `net/if_var_status.h` records) and the type of the constants.

- **arm64 nesting**: deepest declarator parentheses 2 (`sqlite3.h:1543`); deepest combined `( [ {` nesting in one external declaration outside bodies 8 (`sys/_types/_fd_def.h:51`); deepest brace (record-in-record) nesting 4 (`AppleEXR.h:788`).
- **x86 nesting**: deepest declarator parentheses 2 (`sqlite3.h:1543`); deepest combined `( [ {` nesting in one external declaration outside bodies 8 (`sys/_types/_fd_def.h:51`); deepest brace (record-in-record) nesting 4 (`AppleEXR.h:788`).

Declarator shapes beyond Linux's: functions returning function pointers (`void (*signal(int, void (*)(int)))(int);`, `sys/signal.h:392`, plus `bsd_signal`/`sigset` in `signal.h`; 211 headers), declarator parentheses of depth 2 in a member (`void (*(*xDlSym)(sqlite3_vfs*, void*, const char*zSymbol))(void);`, `sqlite3.h:1543`), **Apple Blocks** `^` declarators (`typedef void (^es_handler_block_t)(es_client_t *, const es_message_t *);`, `EndpointSecurity/ESClient.h:698`; `AppleEXR.h:733`; unguarded, Apple clang enables `-fblocks` by default, so these 2 headers are in the corpus and need `^` in declarators), K&R unprototyped declarations `f()` (Sun RPC: `rpc/svc.h:315` `rpctest_service()`, `rpcsvc/*`) and unprototyped function-pointer members (`int (*fts_compar)();` `fts_compat.h:88`, `rpc/auth.h:141`), `[restrict]` array parameters, and `tgmath.h:44` `static _Argument_type_is_not_arithmetic __tg_promote(...);` — a prototype **with `...` and no named parameter** (C23; Clang accepts it in C11) among 273 `static` `__attribute__((__overloadable__))` declarations of `__tg_promote`. The file-scope stray `;` (466 positions, 169 headers) is mostly `curses.h`/`ncurses.h` (212 each: the declarations end in `__asm(...) ;` after a macro that already ends the declaration), `sys/kernel_types.h` (20), `sys/rbtree.h`, and `__BEGIN_DECLS;` (`bootstrap.h:14`, empty in C). `_Static_assert` comes from Mach (`mach/message.h:299` `xnu_static_assert_struct_size(mach_msg_type_descriptor_t, 12);`), 21 positions, 105 headers.

## 4. Expressions in declarations

Part 5 subset = literals, enumeration constants, unary/binary/conditional on integers, casts to integer types, `sizeof`/`_Alignof` of a type or of a subset expression; initializers and expression `typeof` are "not yet supported" wholesale. The analyzer also classifies the arguments of attributes: a string literal, an identifier that is not an enumerator (`__printf__` when it does not parse as a plain archetype), a floating literal or `name=value` counts as "not yet". U/H = unique expressions / headers.

| context | arm64 ok | arm64 not-yet | x86 ok | x86 not-yet | forms seen (U arm64) |
|---|---|---|---|---|---|
| `array-bound:file` | 11/68 | 0/0 | 11/70 | 0/0 | int-literal 11, unary - 1, sizeof-type 1, conditional 1, binary 1 |
| `array-bound:member` | 797/797 | 0/0 | 809/796 | 0/0 | int-literal 784, binary 42, enumerator 16, sizeof-type 15, conditional 2, cast-to-integer 2, unary - 1 |
| `array-bound:param` | 29/124 | 0/0 | 29/124 | 0/0 | int-literal 29 |
| `array-bound:typedef` | 58/716 | 0/0 | 58/714 | 0/0 | int-literal 58, binary 2 |
| `attr:aligned` | 90/314 | 0/0 | 85/113 | 0/0 | int-literal 89, sizeof-type 1 |
| `attr:availability` | 0/0 | 8/1 | 0/0 | 8/1 | identifier:object/function 8, assignment 8, string-literal 4, float-literal 4 |
| `attr:deprecated` | 0/0 | 10/7 | 0/0 | 10/7 | string-literal 10 |
| `attr:format` | 286/156 | 16/22 | 286/156 | 16/22 | int-literal 286, identifier:object/function 16 |
| `attr:format_arg` | 2/120 | 0/0 | 2/120 | 0/0 | int-literal 2 |
| `attr:nonnull` | 236/70 | 0/0 | 236/70 | 0/0 | int-literal 236 |
| `attr:visibility` | 0/0 | 1303/85 | 0/0 | 1305/85 | string-literal 1303 |
| `bitfield-width` | 423/322 | 0/0 | 456/344 | 0/0 | int-literal 423 |
| `enum-value` | 4773/380 | 0/0 | 4752/379 | 0/0 | int-literal 4594, binary 849, enumerator 171, unary - 163, char-literal 15, cast-to-integer 9, sizeof-type 6, unary ~ 2 |
| `init:obj` | 0/0 | 1/1 | 0/0 | 1/1 | unary - 1, int-literal 1 |
| `init:obj:elem` | 0/0 | 34/29 | 0/0 | 34/29 | int-literal 34, cast-to-ptr 2 |
| `static_assert` | 21/105 | 0/0 | 21/104 | 0/0 | sizeof-type 21, int-literal 21, binary 21 |

**Headers that hit "not yet supported" with the part-5 subset** (anything in a declaration outside function bodies), grouped by the set of contexts:

- arm64: **129 of 1225**: `attr:visibility`: `AppleTextureEncoder.h`, `cache.h`, `cache_callbacks.h`, `cups/array.h`, `cups/backend.h`, `cups/dir.h`, `cups/file.h`, `cups/language.h`, ... (71); `init:obj:elem`: `EndpointSecurity/ESTypes.h`, `corpses/task_corpse.h`, `grp.h`, `hfs/hfs_format.h`, `kern/kcdata.h`, `kern/kern_cdata.h`, `libkern/OSKextLib.h`, `libproc.h`, ... (24); `attr:format`: `apr-1/apr_buckets.h`, `apr-1/apr_file_io.h`, `apr-1/apr_memcache.h`, `apr-1/apr_mmap.h`, `apr-1/apr_network_io.h`, `apr-1/apr_poll.h`, `apr-1/apr_portable.h`, `apr-1/apr_random.h`, ... (20); `attr:visibility`, `init:obj:elem`: `EndpointSecurity/EndpointSecurity.h`, `execinfo.h`, `mach-o/dyld_images.h`, `os/trace.h`, `xpc/xpc.h`; `attr:deprecated`, `attr:visibility`: `cups/cups.h`, `cups/http.h`, `cups/ipp.h`, `cups/pwg.h`, `cups/raster.h`; `attr:deprecated`, `attr:format`, `attr:visibility`: `cups/adminutil.h`, `cups/ppd.h`; `attr:availability`, `attr:visibility`: `AppleArchive/AppleArchive.h`; `attr:visibility`, `init:obj`: `AppleEXR.h`
- x86: **129 of 1221**: `attr:visibility`: `AppleTextureEncoder.h`, `cache.h`, `cache_callbacks.h`, `cups/array.h`, `cups/backend.h`, `cups/dir.h`, `cups/file.h`, `cups/language.h`, ... (71); `init:obj:elem`: `EndpointSecurity/ESTypes.h`, `corpses/task_corpse.h`, `grp.h`, `hfs/hfs_format.h`, `kern/kcdata.h`, `kern/kern_cdata.h`, `libkern/OSKextLib.h`, `libproc.h`, ... (24); `attr:format`: `apr-1/apr_buckets.h`, `apr-1/apr_file_io.h`, `apr-1/apr_memcache.h`, `apr-1/apr_mmap.h`, `apr-1/apr_network_io.h`, `apr-1/apr_poll.h`, `apr-1/apr_portable.h`, `apr-1/apr_random.h`, ... (20); `attr:visibility`, `init:obj:elem`: `EndpointSecurity/EndpointSecurity.h`, `execinfo.h`, `mach-o/dyld_images.h`, `os/trace.h`, `xpc/xpc.h`; `attr:deprecated`, `attr:visibility`: `cups/cups.h`, `cups/http.h`, `cups/ipp.h`, `cups/pwg.h`, `cups/raster.h`; `attr:deprecated`, `attr:format`, `attr:visibility`: `cups/adminutil.h`, `cups/ppd.h`; `attr:availability`, `attr:visibility`: `AppleArchive/AppleArchive.h`; `attr:visibility`, `init:obj`: `AppleEXR.h`

Most of them are only attribute arguments: `visibility("default")` (1303 positions, 85 headers: `objc/runtime.h`, ICU `unicode/*`, `launch.h`, EndpointSecurity, dispatch after the first specifier; cups after the declarator; `dns_sd.h` and AppleArchive before the specifiers), `format(printf, ...)` whose archetype is a declared function name, cups' `deprecated("...")` and AppleArchive's `availability(...)`. If attribute arguments are parsed as balanced token sequences (or the part-5 subset admits string literals and bare identifiers in attributes), what remains are the **initializers** (35 positions, 30 headers): `uuid/uuid.h:47` `UUID_DEFINE`'s `static const uuid_t name __attribute__ ((unused)) = {u0,...,u15}` (16 literals), Mach's `NDR_record` in `mach/arm/ndr_def.h` / `mach/i386/ndr_def.h` (`{ 0, 0, ... }`, 8 elements with comments), `kern/kcdata.h:1757` (`((void*)0)`, casts to pointers) and `AppleEXR.h:1824` `static const unsigned long axr_encoder_seek_end = -1UL;`; reached by `grp.h`, `execinfo.h`, `hfs/hfs_format.h`, EndpointSecurity and others.

Enumeration constants beyond `int` (goal 6), computed as on Linux with C's literal typing and usual arithmetic conversions (`sizeof` taken as 8; the analyzer's evaluator, so a value built from `sizeof` can be off, e.g. hfs's 0xffffffffffffffe8), and without the fixed underlying types of the 14 enums above:

- `fits-unsigned-int`: arm64 6/73, x86 6/73 enums: `dns_sd.h:629` `kDNSServiceFlagsAllowExpiredAnswers = 0x80000000 (2 of 43 enumerators; min 1, max 0x80000000)`; `hfs/hfs_format.h:622` `kHFSUnusedNodeFixMask = 0x80000000 (1 of 25 enumerators; min 7, max 0x80000000)`; `hfs/hfs_format.h:628` `kHFSUnusedNodesFixDate = 0xc5ef2480 (1 of 2 enumerators; min 1237939200, max 0xc5ef2480)`; `infiniband/verbs.h:263` `IBV_RX_HASH_INNER = 0x80000000 (1 of 10 enumerators; min 1, max 0x80000000)`
- `needs-long`: arm64 1/3, x86 1/3 enums: `kern/kcdata.h:708` `kTaskSharedRegionOther = 0x80000000 (12 of 40 enumerators; min 4, max 0x40000000000)`
- `needs-unsigned-long`: arm64 3/8, x86 3/8 enums: `AppleArchive/AAFlagSet.h:130` `AA_FLAG_VERBOSITY_1 = 0x4000000000000000 (3 of 15 enumerators; min 0, max 0xc000000000000000)`; `dispatch/time.h:75` `DISPATCH_WALLTIME_NOW = 0xfffffffffffffffe (1 of 1 enumerators; min 18446744073709551614, max 0xffffffffffffff`; `hfs/hfs_format.h:581` `kHFSCatalogKeyMinimumLength = 0xffffffffffffffe8 (1 of 9 enumerators; min 0, max 0xffffffffffffffe8)`

## 5. Function bodies, pragmas, other GNU syntax

- **arm64 function definitions**: 618 unique by (file, line, name), reached by 469 headers; kinds non-inline-static 259, inline-static 240, inline-extern 119; body sizes in tokens: median 12, max 205, total 13,788. Files: `tgmath.h` 259, `checkint.h` 52, `architecture/byte_order.h` 35, `objc/objc-auto.h` 30, `AppleArchive/AEAContext.h` 28, `_ctype.h` 26, `kern/kcdata.h` 26, `xlocale/_ctype.h` 25. Largest: `NXSwapHostDoubleToBig` 205 (`architecture/byte_order.h:257`), `__checkint_int64_mul_signed_signed` 198 (`checkint.h:270`), `NXSwapBigDoubleToHost` 178 (`architecture/byte_order.h:203`), `NXSwapLongLong` 177 (`architecture/byte_order.h:72`).
- **x86 function definitions**: 624 unique by (file, line, name), reached by 470 headers; kinds non-inline-static 259, inline-static 246, inline-extern 119; body sizes in tokens: median 12, max 205, total 13,846. Files: `tgmath.h` 259, `checkint.h` 52, `architecture/byte_order.h` 35, `objc/objc-auto.h` 30, `AppleArchive/AEAContext.h` 28, `_ctype.h` 26, `kern/kcdata.h` 26, `xlocale/_ctype.h` 25. Largest: `NXSwapHostDoubleToBig` 205 (`architecture/byte_order.h:257`), `__checkint_int64_mul_signed_signed` 198 (`checkint.h:270`), `NXSwapBigDoubleToHost` 178 (`architecture/byte_order.h:203`), `NXSwapLongLong` 177 (`architecture/byte_order.h:72`).

- Kinds: `inline-extern` is `extern __inline __attribute__((__gnu_inline__)) int isalnum(int _c) {...}` (`_ctype.h:139`, `___wctype.h`: Libc's `__DARWIN_CTYPE_inline` for GCC < 5 means GNU89 extern inline: the body is only for inlining, no external definition is emitted); also `math.h` (classification), `xlocale/_ctype.h`, `_wctype.h`, `sys/_types/_fd_def.h`; `inline-static` the `static __inline__` helpers (`checkint.h` 52, `architecture/byte_order.h`, `objc/objc-auto.h`, AppleArchive, `kern/kcdata.h`, `infiniband/verbs.h`, `sys/endian.h`); `non-inline-static` is `tgmath.h` (259 static overloadable functions, defined).
- Inside bodies (arm64 U/H): `asm-statement` 1/6, `builtin|__builtin_constant_p` 18/17, `builtin|__builtin_expect` 54/7, `builtin|__builtin_fabs` 3/3, `builtin|__builtin_fabsf` 3/3, `builtin|__builtin_fabsl` 3/3, `builtin|__builtin_inf` 2/3, `builtin|__builtin_inff` 2/3, `builtin|__builtin_infl` 2/3, `builtin|__builtin_offsetof` 4/1, `statement-expression` 3/1 (x86: `asm-statement` 9/412, `builtin|__builtin_constant_p` 18/17, `builtin|__builtin_expect` 54/7, `builtin|__builtin_fabs` 3/3, `builtin|__builtin_fabsf` 3/3, `builtin|__builtin_fabsl` 3/3, `builtin|__builtin_inf` 2/3, `builtin|__builtin_inff` 2/3, `builtin|__builtin_infl` 2/3, `builtin|__builtin_offsetof` 4/1, `statement-expression` 3/1). The asm statements: arm64 one, `dispatch/once.h:115` `dispatch_compiler_barrier()` = `__asm__ __volatile__("" ::: "memory")` (6 headers); x86 also `libkern/i386/_OSByteOrder.h:66,101` `__asm__ ("bswap   %0" : "+r" (_data));` (subc answers 0 to `__has_builtin(__builtin_bswap32)`, so the asm path is taken; the 9 x86 positions are reached by 412 headers) and `architecture/i386/pio.h` (`inb`/`outb`). Statement expressions only in `infiniband/verbs.h` (3, in bodies). `__builtin_expect`, `__builtin_constant_p`, `__builtin_fabs*`, `__builtin_inf*` and `__builtin_offsetof` (4, one header) appear only in bodies; `__typeof__` twice in bodies (1 header). No case range, label address, computed goto, nested function, `__label__` or `__auto_type`.
- `#pragma` lines in the output: arm64 `#pragma clang diagnostic ignored "-Wdeprecated-declarations"` (in-record) 2/53, `#pragma clang diagnostic ignored "-Wdocumentation"` (between-decls) 1/1, `#pragma clang diagnostic ignored "-Wincompatible-library-redeclaration"` (between-decls) 5/5, `#pragma clang diagnostic ignored "-Wstrict-prototypes"` (between-decls) 1/1, `#pragma clang diagnostic pop` (between-decls) 7/7, `#pragma clang diagnostic pop` (in-record) 2/53, `#pragma clang diagnostic push` (between-decls) 7/7, `#pragma clang diagnostic push` (in-record) 2/53, `#pragma pack()` (between-decls) 26/211, `#pragma pack(1)` (between-decls) 2/100, `#pragma pack(4)` (between-decls) 24/146, `#pragma pack(pop)` (between-decls) 583/108, `#pragma pack(push, 1)` (between-decls) 3/66, `#pragma pack(push, 2)` (between-decls) 1/2, `#pragma pack(push, 4)` (between-decls) 579/105; x86 `#pragma clang diagnostic ignored "-Wdeprecated-declarations"` (in-record) 2/53, `#pragma clang diagnostic ignored "-Wdocumentation"` (between-decls) 1/1, `#pragma clang diagnostic ignored "-Wincompatible-library-redeclaration"` (between-decls) 5/5, `#pragma clang diagnostic ignored "-Wstrict-prototypes"` (between-decls) 1/1, `#pragma clang diagnostic pop` (between-decls) 7/7, `#pragma clang diagnostic pop` (in-record) 2/53, `#pragma clang diagnostic push` (between-decls) 7/7, `#pragma clang diagnostic push` (in-record) 2/53, `#pragma pack()` (between-decls) 26/196, `#pragma pack(1)` (between-decls) 2/83, `#pragma pack(4)` (between-decls) 24/146, `#pragma pack(pop)` (between-decls) 585/115, `#pragma pack(push, 1)` (between-decls) 3/66, `#pragma pack(push, 2)` (between-decls) 1/2, `#pragma pack(push, 4)` (between-decls) 579/104, `#pragma pack(push,2)` (between-decls) 2/8.
- So, unlike Linux: `#pragma pack(push, N)` / `pack(pop)` (N in 1, 2, 4; `push,2` without the space on x86 only) dominate (Mach `#pragma pack(push, 4)` ... `pack(pop)` around each message structure in the MIG headers `mach/task.h`, `mach/mach_port.h`, ...), `pack(4)` / `pack()` (`net/if.h`, `sys/fcntl.h`, `sys/mount.h`, `mach/mig_errors.h`) and `pack(1)` (`sys/kauth.h`, `mach/vm_types.h`) remain; and `#pragma clang diagnostic push` / `ignored "-W..."` / `pop` occur, twice **inside a record** (`libxml/globals.h:132,164`, 53 headers) — the token stream must let a diagnostic pragma pass between member declarations. No `#pragma options align`, no `ms_struct`, no `_Pragma` leftovers.

## 6. The Linux report's expectations for macOS, against the measurement

| expectation (corpus-linux.md section 6) | measured |
|---|---|
| Asm labels on functions, `__asm("_" "f" "$SUFFIX")`, `$INODE64` on x86, mostly bare on arm64, spelled `__asm`, rarely `__asm__` | **confirmed**: arm64 602 / x86 602 function positions with `__asm`, 3 with `__asm__` (dispatch `$V2`), one object (`timezone`); the commonest suffix is ncurses' `$NCURSES60` (424), then none; `$INODE64` (37) and `$1050` (3) x86 only; attributes do follow the label (`__format__`, 3 positions) |
| cdefs.h attributes: `__noreturn__`, `__const__`, `__unused__`, `__deprecated__` without a string, `__format__`, `__warn_unused_result__`, `__always_inline__`; `availability`, `swift_*`, nullability, bounds-safety absent | **mostly confirmed**: all present; `deprecated("msg")` does occur (cups, 10, its own macro), and `availability(...)` occurs unconditionally in AppleArchive (4); `swift_*`, nullability, `__counted_by`, `enum_extensibility` absent |
| `weak_import` / `deprecated` from legacy `__OSX_AVAILABLE_*` | `weak_import` 17/29, plain `deprecated` after 312 function declarators (`krb5/krb5.h` 242, `gssapi/*` 52, cups), `unavailable` 18 (objc) |
| `os/base.h`/dispatch: `visibility("default")`, `__nothrow__`, `__nonnull__` with and without lists, `__malloc__`, `__sentinel__`, `__pure__`, `__const__`, `__noinline__`, `__always_inline__` | **confirmed** except `__noinline__` (0); plus `__overloadable__` (tgmath, AppleArchive), `__transparent_union__` (`dispatch/object.h:139`), `__gnu_inline__` (138 extern-inline definitions) |
| Attribute positions: before the specifiers, after the declarator, after an asm label, on records | **confirmed**, plus after the first specifier (the commonest), on parameters (`__unused`), after a `*` (expat) and on typedef declarators |
| Layout attributes `aligned(N)` on thread states, `__packed__`, `#pragma pack(push, N)`/`pack(pop)`/`pack(4)` | **confirmed**: `aligned(int)` arm64 89/313, `packed` 152/111; pack push/pop around ~580 Mach structures; one `struct __attribute__((packed)) S {` (arm64) |
| No `mode`, `vector_size`, `ext_vector_type` | **confirmed** (0) |
| `__inline` much | **confirmed**: 186/403 |
| `__restrict` likely to survive in thousands | **wrong**: 0; cdefs.h gives `restrict` (628 positions) |
| `__const`, `__signed`, `__volatile` possible | `__signed` once (52 headers); `__const`, `__volatile` 0 |
| `__typeof__`, `__extension__` rare | `__typeof__` 2 (bodies only), `__extension__` 0 |
| Binary constants in `Spatial/` | not in the corpus: `Spatial/` is rejected (section 0); 0 binary literals elsewhere |
| `_Static_assert`, `_Alignas` rare | `_Static_assert` 21/105 (Mach); `_Alignas` 0 |
| Blocks (`^`) hidden: `__BLOCKS__` undefined | **wrong for 2 headers**: `EndpointSecurity/ESClient.h` and `AppleEXR.h` declare block types unconditionally (3 positions); Apple clang accepts them |
| `__darwin_va_list` = `__builtin_va_list` | **confirmed** |
| Inline bodies: `_ctype.h`, `_OSByteOrder.h` (asm on x86), math, `_fd_def.h`; more and larger than Linux's | **confirmed** (section 5); x86 bswap asm reached by 412 headers |
| (not predicted) | enums with a fixed underlying type (14, incl. `malloc/malloc.h`); `_Float16` (math.h); `__uint128_t` (arm64, 291 headers); `...` without a named parameter (tgmath.h); functions returning function pointers (`signal`); K&R `f()` (Sun RPC); `#pragma clang diagnostic` inside a record |

## 7. Consequences for the part-5 plan (macOS)

1. With the analyzer's classification, the part-5 subset covers every declaration of 1096/1225 (arm64) and 1092/1221 (x86) corpus headers. If attribute arguments are taken as balanced token sequences, or the subset admits there what the SDK writes (string literals, identifiers, and availability's `deprecated=11.0, replacement="..."`), only the headers with initializers remain: 30 (arm64) / 30 (x86), the static `const` tables of section 4, plus the 6 headers with fixed-type enums.
2. New syntax the Mac needs that Linux does not: **asm labels** after any declarator (functions and objects; adjacent string literals; before attributes; `__asm` and `__asm__`); attributes **before the specifiers, after the first specifier, after a declarator, after an asm label, on parameters, after a `*` and after `struct`**, with arguments that are integer lists, identifiers, string literals and `name=value` (availability); several attributes per specifier and several specifiers in a row; **enums with a fixed underlying type** (a typedef name; it sets the enum's size and the constants' type); **Blocks** `^` in declarators (2 headers; or leave them out); `...` as the only parameter; functions returning function pointers; declarator parentheses of depth 2; K&R `()` declarations and unprototyped function-pointer members; `[restrict]` parameters; `_Static_assert` at file scope; `extern __inline __attribute__((__gnu_inline__))` definitions (GNU89 semantics) and `static` overloadable declarations (tgmath.h: `overloadable` is real C overloading).
3. Types: `_Float16` (3 headers, both targets), `__uint128_t` (arm64, 291 headers), `_Complex`, `long double`, `__builtin_va_list`; `transparent_union` on a typedef (`dispatch/object.h`, 6 headers) affects argument passing and compatibility.
4. Layout: `#pragma pack(push, N)`/`pack(pop)`/`pack(N)`/`pack()`, `aligned(N)` after record bodies and on members/typedefs, `packed` after record bodies and once after `struct`, fixed-type enums (`uint8_t`/`uint32_t`/`uint64_t`/`int32_t`), enums beyond `int` (10 enums, 3 needing `unsigned long`), zero-length arrays (2), one empty struct (`sys/user.h:86`), flexible array members (7), unnamed bit-fields.
5. The token stream must let `#pragma clang diagnostic push/ignored/pop` through between declarations and **between member declarations** (libxml, 53 headers).
6. Not needed on the Mac: `__extension__`, `__typeof__` outside bodies, `__restrict`, `__const`/`__volatile`, `_Alignas`/`_Alignof`, `_Noreturn`, `_Thread_local`, `_Atomic`, `_Generic`, `mode`/`vector_size`, `may_alias`, statement expressions outside bodies.
7. Parser limits: declarator parentheses depth 2, record nesting and expression nesting as in section 3; far below a 256 limit.
8. Function bodies to skip: section 5; brace matching suffices (asm statements and statement expressions are inside bodies only).

## Closing

`git status --porcelain` is empty in the worktree, which is detached at `f1c7e5c`. The user's checkout `/Users/tmikov/prog/subc` is clean, on `master` at `34f2674`. The fetch of `xtest/research` added objects and a `FETCH_HEAD` to the shared repository, with no ref or branch. Nothing committed or pushed. The corpus, the outputs and the scripts are kept in `/tmp/r55`.
