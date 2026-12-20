# Part 5 research: the declaration syntax of the Linux sweep corpus

Generated 2026-12-19 from `subc -E` output (subc `parser` @ 9aad404, its own macros, native search list) by `/tmp/p5research/scripts/{gen,analyze,report}.py`. Counts are **U/H = unique source positions (file:line:col after line markers) / corpus headers whose output contains it**; "x86" = x86_64-linux-gnu, "a64" = aarch64-linux-gnu. Positions are header:line of the original file (`/usr/include/` and the multiarch or cross prefix stripped; `subc/` = subc's own `lib/include`). Function bodies are skipped by brace matching and scanned separately; everything else is parsed by a GNU-C11 recursive-descent parser in Python (typedef tracking, full expression grammar, enumerator values computed). It parsed every corpus header of both targets with **0 parse errors**.

## 0. The corpus

- **x86**: native sweep (`--cc gcc`) judges 1212 headers `same` (0 different). Clang 18 `-fsyntax-only -std=gnu11` rejects 32 of their preprocessed outputs, leaving **1180 corpus headers**, 1,065,245 tokens in all (mean 902; 110,928 = 10.4% inside function bodies). Largest: `linux/cec-funcs.h` 14,251 tokens.
- **a64**: native sweep (`--cc aarch64-linux-gnu-gcc`) judges 1181 headers `same` (0 different). Clang 18 `-fsyntax-only -std=gnu11` rejects 33 of their preprocessed outputs, leaving **1148 corpus headers**, 1,065,439 tokens in all (mean 928; 124,984 = 11.7% inside function bodies). Largest: `linux/cec-funcs.h` 14,243 tokens.

- Kernel headers differ between the two: x86 `linux-libc-dev` 6.8.0-155, a64 cross 6.8.0-25 (e.g. a64 `linux/virtio_pci.h:243` has `struct __attribute__((packed)) virtio_admin_cmd_hdr`, x86 does not). glibc 2.39 on both.
- **GCC 13 is not usable as the "reference accepts" oracle**: it rejects 57 x86 / 58 a64 outputs, 25 of them only because glibc gives a non-GCC compiler `typedef float _Float32;` (and `_Float64`, `_Float32x`, `_Float64x`; a64 also `typedef long double _Float128;`, `bits/floatn.h:80`) at `bits/floatn-common.h:214..285`, and `_FloatN` are keywords in GCC 13 ("two or more data types"). Clang 18 has no such keywords and accepts. **subc must not make `_Float32`/`_Float64`/`_Float32x`/`_Float64x`/`_Float128` keywords** (25 corpus headers per target typedef them: stdio.h, stdlib.h, math.h, wchar.h, ...). The corpus below uses Clang as the oracle.
- The Clang-rejected `same` headers (fragments needing another header): `asm-generic/ucontext.h`, `asm/ucontext.h`, `bits/getopt_core.h`, `bits/getopt_ext.h`, `bits/mathcalls-helper-functions.h`, `bits/strings_fortified.h`, `bits/struct_mutex.h`, `bits/struct_stat_time64_helper.h`, `bits/types/cookie_io_functions_t.h`, `bits/types/struct_FILE.h`, `bits/types/struct_msqid64_ds_helper.h`, `bits/types/struct_semid64_ds_helper.h`, `bits/types/struct_shmid64_ds_helper.h`, `gawkapi.h`, `linux/apparmor.h`, `linux/coda.h`, `linux/errqueue.h`, `linux/hdlc/ioctl.h`, `linux/omapfb.h`, `linux/phonet.h`, `linux/sctp.h`, `linux/sysctl.h`, `linux/usb/audio.h`, `z3_algebraic.h`, `z3_api.h`, `z3_ast_containers.h`, `z3_fixedpoint.h`, `z3_fpa.h`, `z3_optimization.h`, `z3_polynomial.h`, `z3_rcf.h`, `z3_spacer.h` (x86; a64 is the same set plus/minus kernel-version differences, 33). Errors are "unknown type name", incomplete field types, undeclared identifiers (`NULL`, `MSG_FIN`), and z3's K&R-style "parameter list without types" in a non-definition.

## 1. `__attribute__((...))`

`__attribute__` tokens: x86 695 positions in 142 headers, a64 686 in 142. The spelling `__attribute` never occurs. By file: x86 linux/ 597, rdma/ 87, asm/ 10, arpa/ 4 (glibc `arpa/tftp.h:57-62`, packed, the only glibc source; glibc's other attributes are behind `__GNUC__`), asm-generic/ 2. One attribute per specifier except `__attribute__((packed, aligned(4)))` (`linux/pps.h:64`, `linux/adfs_fs.h:38`, x86 `asm/statfs.h:10` via `ARCH_PACK_COMPAT_STATFS64`), `packed, aligned(2)` (`linux/bpf.h:7077`) and `packed, deprecated` (`linux/usb/functionfs.h:56`). Only five attribute names occur:

| attribute (spellings) | x86 U/H | a64 U/H | argument shapes | changes layout/type? |
|---|---|---|---|---|
| `aligned` (__aligned__, aligned) | 319/52 | 319/53 | (expr), (int) | **yes** (alignment of member/record/typedef) |
| `deprecated` (deprecated) | 1/1 | 1/1 | (none) | no (hint) |
| `may_alias` (__may_alias__) | 1/2 | 1/2 | (none) | type property (aliasing), not layout; Clang keeps it on the typedef/record |
| `packed` (__packed__, packed) | 377/104 | 367/102 | (none) | **yes** |
| `unused` (__unused__) | 2/1 | 2/1 | (none) | no (hint) |

`(int)` = one integer literal (values: 8 x310, 4 x4, 2, 16 (a64), 64, 256); `(expr)` = `aligned(4 * sizeof(__u64))` (`linux/rseq.h:54`, twice), inside the part-5 subset. `aligned` without argument, `mode`, `vector_size`, `ext_vector_type`, `transparent_union`, `ms_struct`, `gcc_struct`, `cleanup`, `format`, `nonnull`, `noreturn`, `visibility`, `section`, `weak`, `alias`, `nothrow`, `const`, `pure`, `malloc`, `warn_unused_result` and `__attribute` never occur (glibc's `__attribute_*__` macros all expand to nothing without `__GNUC__`).

Positions (owner:place; U/H per target):

| attribute @ position | x86 | a64 | example |
|---|---|---|---|
| `aligned|after-struct-body` | 23/9 | 23/9 | `asm-generic/statfs.h:82` `aligned(int)` |
| `aligned|after-union-body` | 19/1 | 18/1 | `linux/bpf.h:1745` `aligned(int)` |
| `aligned|member:after-declarator` | 22/19 | 23/20 | `linux/can.h:133` `aligned(int)` |
| `aligned|member:spec-after` | 255/25 | 255/25 | `linux/bpf.h:1431` `aligned(int)` |
| `deprecated|after-struct-body` | 1/1 | 1/1 | `linux/usb/functionfs.h:56` `deprecated` |
| `may_alias|after-struct-body` | 1/2 | 1/2 | `linux/btrfs.h:576` `__may_alias__` |
| `packed|after-enum-body` | 1/1 | 1/1 | `linux/usb/ch11.h:297` `packed` |
| `packed|after-struct-body` | 359/96 | 348/94 | `arpa/tftp.h:59` `__packed__` |
| `packed|after-struct-keyword` | 0/0 | 5/1 | `linux/virtio_pci.h:243` `packed` |
| `packed|after-union-body` | 12/14 | 8/12 | `arpa/tftp.h:57` `__packed__` |
| `packed|member:after-declarator` | 5/1 | 5/1 | `linux/toshiba.h:40` `packed` |
| `unused|obj:after-declarator` | 2/1 | 2/1 | `linux/cxl_mem.h:62` `__unused__` |

Reading the table: `member:spec-after` is `__u64 __attribute__((aligned(8))) key;` (from the `__aligned_u64` typedef macro, `linux/bpf.h:1431`), i.e. inside the specifier list after the type specifier; `member:after-declarator` is `int x __attribute__((aligned(8)));` (`linux/can.h:133`); `after-struct-body` is `struct s {...} __attribute__((packed));`; `after-struct-keyword` is `struct __attribute__((packed)) S {` (a64 only, 5); `after-enum-body` is `enum {...} __attribute__((packed));` (`linux/usb/ch11.h:297`: packed enum => **size 1**, a layout change on an enum); `obj:after-declarator` is cxl_mem.h's `static const char *const cxl_command_names[] __attribute__((__unused__)) = {...}`. No attribute appears on a parameter, a pointer declarator, inside a declarator's parentheses, on an enumerator, on a function declaration or definition, or before the specifiers.

## 2. Keywords, alternative spellings, special types

Every token that is a C11 keyword, a GNU alternative keyword or a `__builtin*` name, outside function bodies (inside bodies in section 5). U/H x86 | a64, first position:

| token | x86 U/H | a64 U/H | first |
|---|---|---|---|
| `struct` | 6816/906 | 6619/887 | `a.out.h:8` |
| `int` | 5837/913 | 5654/892 | `a.out.h:11` |
| `extern` | 3087/242 | 3064/238 | `aio.h:143` |
| `char` | 2550/892 | 2535/871 | `a.out.h:94` |
| `unsigned` | 2531/891 | 2284/870 | `a.out.h:10` |
| `enum` | 2007/465 | 1993/461 | `a.out.h:20` |
| `const` | 1820/291 | 1814/288 | `aio.h:149` |
| `void` | 1435/826 | 1343/813 | `aio.h:39` |
| `long` | 1285/852 | 1071/834 | `a.out.h:10` |
| `typedef` | 1019/868 | 996/852 | `argp.h:35` |
| `double` | 815/47 | 816/46 | `bits/cmathcalls.h:55` |
| `restrict` | 745/160 | 745/160 | `aio.h:149` |
| `__attribute__` | 695/142 | 686/142 | `arpa/tftp.h:57` |
| `short` | 539/833 | 488/811 | `a.out.h:100` |
| `union` | 530/379 | 514/371 | `a.out.h:92` |
| `float` | 403/30 | 402/29 | `bits/cmathcalls.h:55` |
| `static` | 362/202 | 355/204 | `asm/amd_hsmp.h:91` |
| `__inline__` | 346/117 | 340/114 | `asm/swab.h:8` |
| `_Complex` | 245/1 | 245/1 | `bits/cmathcalls.h:55` |
| `_Bool` | 215/11 | 212/10 | `bits/platform/features.h:31` |
| `sizeof` | 153/709 | 116/696 | `aio.h:52` |
| `__extension__` | 43/4 | 3/3 | `bits/atomic_wide_counter.h:27` |
| `inline` | 31/99 | 31/105 | `bits/byteswap.h:33` |
| `signed` | 17/244 | 15/240 | `bits/struct_rwlock.h:34` |
| `__signed__` | 8/609 | 8/603 | `asm-generic/int-l64.h:20` |
| `__volatile__` | 5/3 | 5/3 | `drm/drm.h:124` |
| `__alignof__` | 4/3 | 4/3 | `asm-generic/siginfo.h:84` |
| `__int128_t` | 3/1 | 0/0 | `bits/link.h:99` |
| `volatile` | 2/95 | 2/97 | `aio.h:39` |
| `_Float32` | 1/25 | 1/25 | `bits/floatn-common.h:214` |
| `_Float32x` | 1/25 | 1/25 | `bits/floatn-common.h:268` |
| `_Float64` | 1/25 | 1/25 | `bits/floatn-common.h:251` |
| `__builtin_va_list` | 1/19 | 1/19 | `subc/stdarg.h:7` |
| `_Float64x` | 1/24 | 1/24 | `bits/floatn-common.h:285` |
| `_Float128` | 0/0 | 1/24 | `bits/floatn.h:80` |
| `__uint128_t` | 0/0 | 8/22 | `asm/ptrace.h:96` |

**Never present on Linux (either target):** asm labels (`asm`, `__asm`, `__asm__` outside bodies: 0), file-scope `asm`, `__typeof__`/`typeof`/`__typeof` (0), `_Static_assert` (0), `_Alignas` (0), `_Alignof` (0; `__alignof__` 4), `_Noreturn` (0), `_Thread_local`/`__thread` (0), `_Atomic` (0), `__restrict`/`__restrict__` (0; glibc gives C99 `restrict`, 745 uses), `__inline` (0), `__const`/`__signed`/`__volatile` (0), `__int128` keyword (0), `_Float16`/`__float128`/`__bf16`/`__fp16`/`_Decimal*` (0), `_Imaginary` (0), `_Generic` (0), `auto`/`register` (0), `__auto_type`, `__label__`, `__real__`/`__imag__` (0), `_Pragma` leftovers (0), `$` in identifiers (0), prefixed string or character literals (0), binary literals `0b` (0).

Present special types: `_Bool` (215 x86 positions, curses/form/menu/ncurses + subc's stdbool users), `_Complex` (245, all in glibc `bits/cmathcalls.h` via complex.h, 1 header), `__int128_t` (x86 only: `bits/link.h:99` `__int128_t __glibc_unused1[4];` in `struct La_x86_64_retval`, 3 positions, 1 header: link.h), `__uint128_t` (a64 only: `asm/ptrace.h:96` `__uint128_t vregs[32]` and 261-268, `asm/sigcontext.h:81`, `sys/user.h:32`; 8 positions, 22 headers incl. signal.h, sys/wait.h, sys/param.h, resolv.h), `__builtin_va_list` (once, subc's `stdarg.h:7` `typedef __builtin_va_list __gnuc_va_list;`, reached by 19 headers per target), `long double` via `double` (glibc math), `_Float32`... as **typedef names** (see 0).

`__extension__` positions: x86 `member:lead` 43/4; a64 `member:lead` 3/3. Only before a member declaration: `bits/atomic_wide_counter.h:27`; `bits/pthreadtypes.h:79` (glibc `bits/atomic_wide_counter.h:27` before an anonymous struct member; x86 `sys/user.h` has 40 `__extension__ unsigned long long int r15;`-style members). Never at file scope, inside specifiers or in expressions.

## 3. Declarations and declarator shapes

| item | x86 U/H | a64 U/H | example |
|---|---|---|---|
| function declarations, extern | 3157/237 | 3150/234 | `aio.h:143` `aio_read` |
| function declarations, no storage class | 875/22 | 853/20 | `arpa/nameser.h:399` `ns_msg_getflag` |
| `static inline` function definitions | 377/200 | 371/203 | `asm/swab.h:8` `__arch_swab32` |
| object declarations, extern | 101/52 | 85/50 | `argp.h:385` `argp_program_version` |
| object definitions, static (with initializer) | 3/2 | 2/1 | `asm/amd_hsmp.h:91` `hsmp_msg_desc_table` |
| typedef declarators | 1020/868 | 997/852 | `argp.h:35` `error_t` |
| tag-only declarations (`struct s {...};`, `struct s;`, `enum {...};`) | 5500/892 | 5400/876 | `a.out.h:8` |
| named struct definitions at file scope | 3714/824 | 3625/808 | `a.out.h:8` |
| anonymous struct definitions at file scope (in typedefs) | 98/804 | 93/787 | `arpa/nameser_compat.h:41` |
| union definitions at file scope, named / anon (`tagdef|union|file|named`, `tagdef|union|file|anon`) | 41/156 / 18/104 | 41/158 / 17/105 | `asm-generic/siginfo.h:8`; `bits/atomic_wide_counter.h:25` |
| struct definitions nested in a member, anon / named (`tagdef|struct|member|anon`, `tagdef|struct|member|named`) | 412/252 / 21/8 | 375/252 / 21/8 | `arpa/tftp.h:53`; `linux/auto_dev-ioctl.h:72` |
| union definitions nested in a member, anon / named (`tagdef|union|member|anon`, `tagdef|union|member|named`) | 411/320 / 0/0 | 396/309 / 0/0 | `a.out.h:92` |
| enum definitions named / anon (`tagdef|enum|file|named`, `tagdef|enum|file|anon`) | 1094/330 / 767/303 | 1084/331 / 764/297 | `a.out.h:20`; `aio.h:102` |
| enum defined inside a struct member | 3/2 | 3/2 | `drm/drm.h:170` |
| enumerators | 17345/465 | 16963/461 | `a.out.h:22` |
| enumerator list with trailing comma | 1021/317 | 1018/313 | `asm/amd_hsmp.h:53` |
| member declarators | 22346/905 | 21370/886 | `a.out.h:10` |
| anonymous struct members (C11) | 95/114 | 82/111 | `asm-generic/siginfo.h:136` `anonymous struct` |
| anonymous union members (C11) | 253/208 | 242/193 | `asm-generic/siginfo.h:74` `anonymous union` |
| tagged anonymous member (MS extension) | 0/0 | 0/0 |  |
| bit-fields, named | 528/71 | 502/64 | `a.out.h:130` |
| bit-fields, unnamed (`int :32;`) | 68/5 | 65/5 | `bits/timex.h:81` `; int:32` |
| bit-field width not a single literal | 0/0 | 0/0 |  |
| flexible array members (`T a[];` last) | 260/208 | 250/203 | `asm/bootparam.h:57` `data` |
| zero-length arrays `T a[0]` (GNU) | 22/20 | 22/20 | `arpa/tftp.h:58` `tu_data` |
| member whose type is a struct ending in a FAM, in a struct (last member) | 3/3 | 3/3 | `linux/fuse.h:996` `dirent` |
| flexible array whose element type is a struct ending in a FAM | 7/8 | 7/8 | `linux/if_pppox.h:153` `tag` |
| member whose type is a struct ending in a FAM, in a union | 19/5 | 19/5 | `linux/dlm_device.h:69` `lock` |
| empty struct `{}` (GNU) | 20/42 | 9/41 | `asm/kvm.h:194` `struct <anon> {}` |
| empty union `{}` (GNU) | 0/0 | 0/0 |  |
| stray `;` inside a struct (GNU) | 1/1 | 1/1 | `linux/nfc.h:280` |
| stray `;` at file scope | 0/0 | 0/0 |  |
| multi-dimensional arrays (`multidim-array|member`) | 53/27 | 51/24 | `asm/kvm.h:170` `fpr[8][16]` |
| function pointer typedefs `typedef R (*t)(...)` | 39/658 | 37/645 | `argp.h:113` `(*argp_parser_t)(int __key, char*__arg, struct argp_state*__state)` |
| function pointer objects `R (*p)(...)` | 3/3 | 3/3 | `argp.h:392` `(*argp_program_version_hook)(FILE*restrict __stream, struct argp_state*restrict ` |
| function pointer members | 73/22 | 67/21 | `argp.h:227` `*(*help_filter)(int __key, const char*__text, void*__input)` |
| declarator parentheses in members | 73/22 | 67/21 | `argp.h:227` `*(*help_filter)(int __key, const char*__text, void*__input)` |
| arrays of function pointers | 0 | 0 | |
| functions returning function pointers | 0 | 0 | |
| function-pointer parameters `R (*)(...)` | 53/23 | 42/22 | `curses.h:771` `int(*)(WINDOW*, int)` |
| parameters of function type (adjusted) | 0/0 | 0/0 |  |
| K&R unprototyped declarations `f()` | 0 | 0 | |
| `()` nested in a declarator | 1/1 | 1/1 | `sudo_plugin.h:99` `(*sudo_hook_fn_t)()` |
| K&R identifier lists / definitions (`kr-definition`) | 0/0 | 0/0 |  |
| variadic prototypes | 80/53 | 80/52 | `argp.h:470` `argp_error` |
| parameters, named / abstract (`param-named`, `param-abstract`) | 6769/332 / 2866/679 | 6659/325 / 2802/664 | `aio.h:143`; `arpa/nameser.h:399` `ns_msg` |
| array parameters `T p[N]` | 26/91 | 26/98 | `net/if.h:195` `char __ifname[16]` |
| array parameters `T p[]` | 157/13 | 157/12 | `aio.h:149` `struct aiocb*const __list[restrict]` |
| array parameters `[restrict]` | 8/4 | 8/4 | `aio.h:149` `const __list[restrict], int __nent` |
| `[static N]`, `[const]`, `[*]` | 0 | 0 | |
| VLA bound naming a parameter | 1/2 | 1/2 | `regex.h:681` `, size_t __nmatch, regmatch_t __pmatch[restrict __nmatch]` |
| abstract declarators with parentheses in type names | 0/0 | 0/0 |  |
| implicit int | 0/0 | 0/0 |  |

- **x86 nesting**: deepest declarator parentheses 1 (`bits/types/sigevent_t.h:38`); deepest combined `( [ {` nesting in one external declaration outside bodies 31 (`linux/comedi.h:1043`, an enumerator value made of macro parentheses); deepest brace (record-in-record) nesting 5 (`bits/types/siginfo_t.h:36`).
- **a64 nesting**: deepest declarator parentheses 1 (`bits/types/sigevent_t.h:38`); deepest combined `( [ {` nesting in one external declaration outside bodies 31 (`linux/comedi.h:1043`, an enumerator value made of macro parentheses); deepest brace (record-in-record) nesting 5 (`bits/types/siginfo_t.h:36`).

Declarator parentheses never exceed one level: only `(*name)(...)` (typedefs, 3 objects in argp.h, function-pointer parameters and members). No function returns a function pointer (glibc's `signal` is declared through the `__sighandler_t` typedef), no array of function pointers, multi-dimensional arrays only as members (53 x86), no `[static]`, `[*]` or qualifier other than `restrict` in array parameters, no parenthesized abstract declarator in a cast or sizeof.

## 4. Expressions in declarations

Part 5 subset = literals, enumeration constants, unary/binary/conditional on integers, casts to integer types, `sizeof`/`_Alignof` of a type or of a subset expression; initializers and expression `typeof` are "not yet supported" wholesale. U/H = unique expressions / headers.

| context | x86 ok | x86 not-yet | a64 ok | a64 not-yet | forms seen (U x86) |
|---|---|---|---|---|---|
| `array-bound:file` | 2/7 | 0/0 | 2/7 | 0/0 | int-literal 2 |
| `array-bound:member` | 2256/854 | 0/0 | 2154/834 | 0/0 | int-literal 2213, binary 202, sizeof-type 35, enumerator 35, conditional 2, alignof-type 2, cast-to-integer 1 |
| `array-bound:param` | 25/89 | 1/2 | 25/96 | 1/2 | int-literal 25, identifier:parameter 1 |
| `array-bound:typedef` | 29/26 | 0/0 | 28/27 | 0/0 | int-literal 28, sizeof-type 17, binary 17, unary ! 16 |
| `attr:aligned` | 319/52 | 0/0 | 319/53 | 0/0 | int-literal 319, sizeof-type 2, binary 2 |
| `bitfield-width` | 596/74 | 0/0 | 567/67 | 0/0 | int-literal 596 |
| `enum-value` | 5225/388 | 0/0 | 4931/385 | 0/0 | int-literal 5105, binary 1302, enumerator 697, char-literal 62, sizeof-type 57, unary - 47, cast-to-integer 29, conditional 24, unary ~ 2 |
| `init:obj:elem` | 0/0 | 160/2 | 0/0 | 46/1 | int-literal 99, enumerator 38, string-literal 23 |

Examples: array bound `(1024 / (8 * sizeof(unsigned long int)))` (`bits/types/__sigset_t.h:7`, 708 headers); `1024 / (8 * (int) sizeof(__fd_mask))` (`sys/select.h:67`, the only cast in an array bound); `(__alignof__(void *) < sizeof(short) ? sizeof(short) : __alignof__(void *))` (`asm-generic/siginfo.h:84`, the only `__alignof__` and conditional in bounds); the negative-size static-assert idiom `typedef char x[1 - 2*!!(sizeof(struct ...) != 128)]` (`linux/vbox_vmmdev_types.h:182`, 16 typedefs); enum values with casts `((__be32)((__u32)((((__u32)(0x00800000) & ...` (`linux/tcp.h:73`, byte-swap macros, 29) and character literals plus `sizeof(struct ...)` in ioctl encodings (`linux/android/binder.h:255`). Bit-field widths are always a single integer literal. No expression in a declaration uses: floating literals, floating arithmetic, casts to non-integer types, `__builtin_offsetof`, any call (`__builtin_*` or other), string literals (outside initializers), compound literals, statement expressions, the comma operator, assignment, `&`, `*`, `[]`, `.`, `->`, `_Generic`, `sizeof` of an expression, or an identifier that is not an enumerator, except the two "not yet" cases below.

**Headers that hit "not yet supported" with the part-5 subset** (anything in a declaration outside function bodies):

- x86: **4 of 1180**: `init:obj:elem`: `asm/amd_hsmp.h`, `linux/cxl_mem.h`; `array-bound:param`: `re_comp.h`, `regex.h`
- a64: **3 of 1148**: `init:obj:elem`: `linux/cxl_mem.h`; `array-bound:param`: `re_comp.h`, `regex.h`

The causes: (1) glibc `regex.h:681` `regexec(..., size_t __nmatch, regmatch_t __pmatch[restrict __nmatch], int __eflags)` -- glibc's `_REGEX_NELTS(n)` gives a C99 compiler without `__STDC_NO_VLA__` a prototype bound naming a parameter (`[restrict __nmatch]`); reached by regex.h and the headers including it. (2) file-scope `static const` tables with initializers: x86 `asm/amd_hsmp.h:91` `static const struct hsmp_msg_desc hsmp_msg_desc_table[] = { {0, 0, HSMP_RSVD}, ... }` (enumerators and literals, 38 rows) and `linux/cxl_mem.h:62` `static const char *const cxl_command_names[] __attribute__((__unused__)) = { { "Invalid Command" }, ... }` (strings, each braced around a scalar). These are the only initializers in the corpus: no `extern` object has one, no other `static const` table.

Enumeration constants beyond `int` (goal 6), computed with C's literal typing and usual arithmetic conversions (`sizeof` taken as 8; it only feeds the ioctl size field):

- `fits-unsigned-int`: x86 15/19, a64 15/19 enums: `linux/android/binder.h:255` `BINDER_WRITE_READ = 0xc0086201 (6 of 14 enumerators; min 1074291203, max 0xc0086211)`; `linux/android/binder.h:362` `BR_ERROR = 0x80087200 (12 of 22 enumerators; min 29185, max 0x80087210)`; `linux/bpf.h:6077` `BPF_RINGBUF_BUSY_BIT = 0x80000000 (1 of 3 enumerators; min 8, max 0x80000000)`; `linux/cn_proc.h:62` `PROC_EVENT_EXIT = 0x80000000 (1 of 11 enumerators; min 0, max 0x80000000)`
- `needs-long`: x86 2/2, a64 2/2 enums: `linux/bpf.h:5999` `BPF_F_INDEX_MASK = 0xffffffff (3 of 3 enumerators; min 4294967295, max 0xfffff00000000)`; `rdma/ib_user_verbs.h:1348` `IB_UVERBS_DEVICE_RAW_SCATTER_FCS = 0x400000000 (5 of 28 enumerators; min 1, max 0x10000000000)`
- `needs-unsigned-long`: x86 2/1, a64 2/1 enums: `linux/perf_event.h:336` `PERF_TXN_ABORT_MASK = 0xffffffff00000000 (1 of 11 enumerators; min 1, max 0xffffffff00000000)`; `linux/perf_event.h:1247` `PERF_CONTEXT_HV = 0xffffffffffffffe0 (7 of 7 enumerators; min 18446744073709547521, max 0xffffffffffffffe0)`

- No enumerator value is left unevaluated by that evaluator; no implicit `prev+1` crosses `INT_MAX`.

## 5. Function bodies, pragmas, other GNU syntax

- **x86 function definitions**: 359 unique, all `static __inline__`/`static inline` by (file, line, name), reached by 200 headers; body sizes in tokens: median 26, max 423, total 15,781. Files: `linux/cec-funcs.h` 152, `linux/cec.h` 22, `linux/nilfs2_ondisk.h` 20, `linux/usb/ch9.h` 18, `linux/swab.h` 16, `linux/nilfs2_api.h` 16, `linux/tipc_config.h` 13, `linux/byteorder/little_endian.h` 12. Largest: `TCM_SET` 423 (`linux/tipc_config.h:395`), `TLV_SET` 334 (`linux/tipc_config.h:297`), `cec_set_digital_service_id` 260 (`linux/cec-funcs.h:190`), `cec_msg_cdc_hec_set_state` 196 (`linux/cec-funcs.h:1776`).
- **a64 function definitions**: 353 unique, all `static __inline__`/`static inline` by (file, line, name), reached by 203 headers; body sizes in tokens: median 26, max 423, total 15,707. Files: `linux/cec-funcs.h` 152, `linux/cec.h` 22, `linux/nilfs2_ondisk.h` 20, `linux/usb/ch9.h` 18, `linux/swab.h` 16, `linux/nilfs2_api.h` 16, `linux/tipc_config.h` 13, `linux/byteorder/little_endian.h` 12. Largest: `TCM_SET` 423 (`linux/tipc_config.h:395`), `TLV_SET` 334 (`linux/tipc_config.h:297`), `cec_set_digital_service_id` 260 (`linux/cec-funcs.h:190`), `cec_msg_cdc_hec_set_state` 196 (`linux/cec-funcs.h:1776`).

- Inside bodies (x86 U/H): `asm-statement` 3/75, `builtin|__builtin_constant_p` 19/73, `builtin|__builtin_offsetof` 1/1 (a64: `builtin|__builtin_constant_p` 19/73, `builtin|__builtin_offsetof` 1/1). The x86 asm statements are `__asm__("bswapl %0" : "=r" (val) : "0" (val));` in `asm/swab.h:10,31` (`__arch_swab32/64`, reached by 75 headers) and one in glibc `bits/platform/features.h:37`; `__builtin_constant_p` in `linux/swab.h`; `__builtin_offsetof` once in `linux/btrfs_tree.h:971`; `__func__` once (`libsync.h:125`). No statement expression, case range, label address, computed goto, nested function, `__label__` or `__auto_type`, in bodies or out. No function definition carries an attribute or asm label; no K&R definition.
- `__builtin_va_list`: one use, subc's `stdarg.h:7` (typedef), 19 headers per target. `__builtin_offsetof`: none outside a body.
- `#pragma` lines in the output (all `pack`, all between declarations, none inside a record): x86 `#pragma pack()` 3/4, `#pragma pack(1)` 1/2, `#pragma pack(2)` 1/1, `#pragma pack(4)` 1/1 (`asm/amd_hsmp.h:8` pack(4)...pack(), `linux/cciss_defs.h:54` pack(1), `linux/batadv_packet.h:193` pack(2)); a64 `#pragma pack()` 2/3, `#pragma pack(1)` 1/2, `#pragma pack(2)` 1/1. No `push`/`pop` forms. `_Pragma` leftovers: 0.
- Attributes in odd places: only `struct __attribute__((packed)) name {` (a64 `linux/virtio_pci.h:243`, 5 positions in 1 header) and `enum {...} __attribute__((packed))` (`linux/usb/ch11.h:297`).

## 6. What to expect from the macOS SDK (not measured; no SDK on this machine)

subc says GCC 4.2.1 (`__GNUC__` 4, `__GNUC_MINOR__` 2) and answers 0 to every `__has_feature`/`__has_extension`/`__has_attribute`/`__has_builtin`. From the structure of Apple's `sys/cdefs.h`, `Availability*.h`, `os/base.h` and the `_types`/`_structs` headers, expect the SDK output to differ from Linux's in kind, not just volume. To be confirmed by running `analyze.py` on the Mac (it takes any `subc -E` output; the gist channel can carry it):

- **Asm labels everywhere on functions:** `__DARWIN_ALIAS(f)`, `__DARWIN_ALIAS_C(f)`, `__DARWIN_INODE64(f)`, `__DARWIN_EXTSN(f)`, `__DARWIN_1050(f)` all become `__asm("_" "f" "$SUFFIX")` (adjacent string literals; x86-64 gets `$INODE64` on the stat/readdir family and `$DARWIN_EXTSN`, arm64 mostly bare `"_f"`), after the function declarator and often followed by attributes (`... __DARWIN_ALIAS(x) __attribute__((...));`) or by more availability macros. Spelling `__asm`, rarely `__asm__`. The parser must take the label before and between attribute specifiers after any declarator of a declaration, not only functions.
- **GNU attributes from cdefs.h with GCC 4.2.1:** `__dead2` = `__attribute__((__noreturn__))`, `__pure2` = `__attribute__((__const__))`, `__unused`, `__used`, `__deprecated` (plain: the `deprecated("msg")` form is gated on GCC >= 4.5 or `__has_extension`, so expect no string argument), `__printflike(f,a)` = `__attribute__((__format__ (__printf__, f, a)))`, `__printf0like` (`__printf0__`), `__scanflike`, `__strftimelike` (`__strftime__`, f, 0), `__result_use_check` = `__warn_unused_result__`, `__header_always_inline` = `inline __attribute__((__always_inline__))`, `__unavailable`; `__alloc_size`, `__cold`, `__not_tail_called`, `__attribute__((availability(...)))`, `swift_*`, `enum_extensibility`, `__counted_by`/bounds-safety and nullability all gated on `__has_attribute`/`__has_feature` -> absent. Legacy `__OSX_AVAILABLE_*` may still yield `__attribute__((weak_import))` / `__attribute__((deprecated))` depending on the deployment target. `os/base.h`/dispatch add `visibility("default")`, `__nothrow__`, `__nonnull__` with and without integer lists, `__malloc__`, `__sentinel__`, `__pure__`, `__const__`, `__noinline__`, `__always_inline__`. So attribute arguments include identifiers (`__printf__`), string literals (`"default"`), integer lists, and nothing that needs more than the part-5 subset. Positions: before the specifiers (`__attribute__((visibility("default"))) extern ...` via `OS_EXPORT`/`DISPATCH_EXPORT`), after the function declarator, after an asm label, and on records.
- **Layout attributes:** `__attribute__((__aligned__(N)))` / `__attribute__((aligned(16)))` on thread-state records (arm64 `__darwin_arm_neon_state64` with `__uint128_t __v[32]`; x86-64 AVX/AVX-512 states), `__attribute__((__packed__))` on a few records, `#pragma pack(push, N)` / `pack(pop)` and `pack(4)` in Mach and some BSD headers (the Linux corpus never uses push/pop). No `mode`, `vector_size` or `ext_vector_type` expected: `simd/` checks `__has_attribute(__ext_vector_type__)` and turns itself off; Clang's intrinsics headers are not in the SDK.
- **Alternative keywords:** `__inline` (much, from `__header_inline`/`_ctype.h`), `__restrict` (cdefs maps it to `restrict` only for non-GNU C99; with `__GNUC__` the GNU keyword is likely to survive, so expect thousands), `__const`, `__signed`, `__volatile` possible; `__typeof__` and `__extension__` mostly in macros, so rare in output. Binary constants `0b...` in `Spatial/` (the design records this). `_Static_assert` and `_Alignas` rare. Blocks (`^`) hidden: `__BLOCKS__` undefined. `__darwin_va_list` = `__builtin_va_list` (`char *` on arm64).
- **Inline bodies:** `_ctype.h`, `libkern/_OSByteOrder.h` (`__builtin_constant_p`, possibly `__asm__` byte swaps on x86-64 since `__has_builtin` answers 0), `math.h` classification inlines, `sys/_types/_fd_def.h` (`__darwin_check_fd_set_overflow` with `__attribute__((__weak_import__))`). More and larger than Linux's 377.

## 7. Consequences for the part-5 plan

1. On Linux the part-5 subset of expressions covers every declaration of 1176/1180 (x86) and 1145/1148 (a64) corpus headers. The rest need part 6: a prototype bound naming a parameter (`regex.h`, `re_comp.h`) and file-scope `static const` initializers (`asm/amd_hsmp.h` x86, `linux/cxl_mem.h`), which also need brace-enclosed scalar initializers (`{ "str" }`) and enumerators in initializers.
2. Every C11 feature Linux exercises: anonymous struct/union members (348 x86), flexible array members (260), bit-fields incl. unnamed `int :32` (`bits/timex.h`), enums with trailing comma, variadic prototypes, `restrict` in `[]` parameters, function-pointer typedefs/params, `_Bool`, `_Complex` (complex.h only), `long double`. Never: `_Static_assert`, `_Alignas`, `_Alignof`, `_Noreturn`, `_Thread_local`, `_Atomic`, `_Generic`, K&R forms (z3's are outside the corpus), unprototyped declarations (one nested `()` in `sudo_plugin.h:99`).
3. GNU extensions Linux needs (goal 6, all Clang-silent in system headers): `__attribute__` `packed`, `aligned(N)`, `packed, aligned(N)` together, `may_alias`, `deprecated`, `unused`, at the positions of section 1 (record/enum body end, after `struct`, in the specifier list after the type, after a member or object declarator before `=`); a **packed enum** (size 1); `__extension__` before member declarations; `__inline__`, `__signed__`, `__volatile__`, `__alignof__`; zero-length arrays (22); empty structs (20 x86 / 9 a64, incl. `__DECLARE_FLEX_ARRAY`'s `struct { } __empty_x;`); a stray `;` in a struct (`linux/nfc.h:280`); a FAM struct as last member of a struct (3), as element of a flexible array (7) and as union member (19); enums beyond `int` (19 enums: 15 fit `unsigned int`, 2 need `long`, 2 need `unsigned long`); `#pragma pack(N)`/`pack()` with N in {1, 2, 4}; `__int128_t` (x86 link.h) / `__uint128_t` (a64, 22 headers); `__builtin_va_list` (19 headers).
4. Things the token stream/keyword table must **not** do: make `_Float32`, `_Float64`, `_Float32x`, `_Float64x`, `_Float128` keywords (glibc typedefs them for subc).
5. Asm labels, `__typeof__`, `__restrict`, `__inline`, `__const`, attributes on functions and parameters, attribute arguments that are identifiers or strings: none on Linux; all come from the macOS SDK (section 6), so their tests must be synthetic until the Mac run.
6. Parser limits: declarator parentheses depth 1, record nesting 5 braces, expression parenthesis nesting up to ~31 in an enumerator value (`linux/comedi.h:1043`); a nesting limit of 256 (Clang's bracket depth default) leaves wide margin.
7. Function definitions to skip: 359 x86 / 353 a64 distinct `static inline` bodies (10-12% of tokens), up to 423 tokens, containing `__asm__` statements (x86) and `__builtin_constant_p`; brace matching suffices.
