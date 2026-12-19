import sys, json, pickle
from collections import defaultdict, Counter
sys.path.insert(0, '/tmp/p5research/scripts')
from analyze import short
from agg import load

R = '/tmp/p5research'
T = {}
for t in ('x86', 'a64'):
    out, ev, hd = load(t)
    T[t] = (out, ev, hd)


def n(t, k):
    ev, hd = T[t][1], T[t][2]
    return len(ev.get(k, {})), len(hd.get(k, set()))


def ex(t, k, m=2, w=100):
    ev = T[t][1].get(k, {})
    r = []
    for key, e in list(sorted(ev.items(), key=lambda kv: (short(kv[0][0]), kv[0][1])))[:m]:
        s = f'`{short(key[0])}:{key[1]}`'
        if e:
            s += ' `' + e[:w].replace('`', "'") + '`'
        r.append(s)
    return '; '.join(r)


def cats(t, prefix):
    return sorted(k for k in T[t][1] if k.startswith(prefix))


def both(k):
    a, b = n('x86', k), n('a64', k)
    return f'{a[0]}/{a[1]}', f'{b[0]}/{b[1]}'


L = []
P = L.append

P('# Part 5 research: the declaration syntax of the Linux sweep corpus')
P('')
P('Generated 2026-12-19 from `subc -E` output (subc `parser` @ 9aad404, its own macros, native '
  'search list) by `/tmp/p5research/scripts/{gen,analyze,report}.py`. Counts are '
  '**U/H = unique source positions (file:line:col after line markers) / corpus headers whose output '
  'contains it**; "x86" = x86_64-linux-gnu, "a64" = aarch64-linux-gnu. Positions are '
  'header:line of the original file (`/usr/include/` and the multiarch or cross prefix stripped; '
  '`subc/` = subc\'s own `lib/include`). Function bodies are skipped by brace matching and scanned '
  'separately; everything else is parsed by a GNU-C11 recursive-descent parser in Python (typedef '
  'tracking, full expression grammar, enumerator values computed). It parsed every corpus header '
  'of both targets with **0 parse errors**.')
P('')
P('## 0. The corpus')
P('')
for t, cc in (('x86', 'gcc'), ('a64', 'aarch64-linux-gnu-gcc')):
    res = json.load(open(f'{R}/pp/{t}.json'))
    out = T[t][0]
    clang_rej = [r for r in res if r['clang']]
    gcc_rej = [r for r in res if r['gcc']]
    ntok = sum(o['ntok'] for o in out)
    nbody = sum(o['nbody'] for o in out)
    big = max(out, key=lambda o: o['ntok'])
    P(f'- **{t}**: native sweep (`--cc {cc}`) judges {len(res)} headers `same` (0 different). '
      f'Clang 18 `-fsyntax-only -std=gnu11` rejects {len(clang_rej)} of their preprocessed outputs, '
      f'leaving **{len(out)} corpus headers**, {ntok:,} tokens in all '
      f'(mean {ntok // len(out):,}; {nbody:,} = {100 * nbody / ntok:.1f}% inside function bodies). '
      f'Largest: `{big["header"]}` {big["ntok"]:,} tokens.')
P('')
P('- Kernel headers differ between the two: x86 `linux-libc-dev` 6.8.0-155, a64 cross '
  '6.8.0-25 (e.g. a64 `linux/virtio_pci.h:243` has `struct __attribute__((packed)) '
  'virtio_admin_cmd_hdr`, x86 does not). glibc 2.39 on both.')
P('- **GCC 13 is not usable as the "reference accepts" oracle**: it rejects 57 x86 / 58 a64 outputs, '
  '25 of them only because glibc gives a non-GCC compiler `typedef float _Float32;` (and `_Float64`, '
  '`_Float32x`, `_Float64x`; a64 also `typedef long double _Float128;`, `bits/floatn.h:80`) at '
  '`bits/floatn-common.h:214..285`, and `_FloatN` are keywords in GCC 13 ("two or more data types"). '
  'Clang 18 has no such keywords and accepts. **subc must not make `_Float32`/`_Float64`/`_Float32x`/'
  '`_Float64x`/`_Float128` keywords** (25 corpus headers per target typedef them: stdio.h, stdlib.h, '
  'math.h, wchar.h, ...). The corpus below uses Clang as the oracle.')
P('- The Clang-rejected `same` headers (fragments needing another header): '
  + ', '.join(f'`{r["name"]}`' for r in json.load(open(f'{R}/pp/x86.json')) if r['clang'])
  + ' (x86; a64 is the same set plus/minus kernel-version differences, 33). Errors are "unknown type '
  'name", incomplete field types, undeclared identifiers (`NULL`, `MSG_FIN`), and z3\'s '
  'K&R-style "parameter list without types" in a non-definition.')
P('')

# --------------------------------------------------------------------------- attributes
P('## 1. `__attribute__((...))`')
P('')
P(f'`__attribute__` tokens: x86 {n("x86", "kwtok|__attribute__")[0]} positions in '
  f'{n("x86", "kwtok|__attribute__")[1]} headers, a64 {n("a64", "kwtok|__attribute__")[0]} in '
  f'{n("a64", "kwtok|__attribute__")[1]}. The spelling `__attribute` never occurs. By file: x86 '
  'linux/ 597, rdma/ 87, asm/ 10, arpa/ 4 (glibc `arpa/tftp.h:57-62`, packed, the only glibc '
  'source; glibc\'s other attributes are behind `__GNUC__`), asm-generic/ 2. One attribute per '
  'specifier except `__attribute__((packed, aligned(4)))` (`linux/pps.h:64`, `linux/adfs_fs.h:38`, '
  'x86 `asm/statfs.h:10` via `ARCH_PACK_COMPAT_STATFS64`), `packed, aligned(2)` '
  '(`linux/bpf.h:7077`) and `packed, deprecated` (`linux/usb/functionfs.h:56`). '
  'Only five attribute names occur:')
P('')
P('| attribute (spellings) | x86 U/H | a64 U/H | argument shapes | changes layout/type? |')
P('|---|---|---|---|---|')
layout = {'aligned': '**yes** (alignment of member/record/typedef)', 'packed': '**yes**',
          'may_alias': 'type property (aliasing), not layout; Clang keeps it on the typedef/record',
          'deprecated': 'no (hint)', 'unused': 'no (hint)'}
names = sorted({k.split('|')[1] for t in T for k in cats(t, 'attrshape|')})
for a in names:
    shapes = sorted({k.split('|')[2] or '(none)' for t in T for k in cats(t, f'attrshape|{a}|')})
    spells = sorted({k.split('|')[1] for t in T for k in cats(t, 'attrspell|')
                     if k.split('|')[1].strip('_') == a})
    xs = sum(n('x86', k)[0] for k in cats('x86', f'attrshape|{a}|'))
    xh = len(set().union(*[T['x86'][2][k] for k in cats('x86', f'attrshape|{a}|')] or [set()]))
    ys = sum(n('a64', k)[0] for k in cats('a64', f'attrshape|{a}|'))
    yh = len(set().union(*[T['a64'][2][k] for k in cats('a64', f'attrshape|{a}|')] or [set()]))
    P(f'| `{a}` ({", ".join(spells)}) | {xs}/{xh} | {ys}/{yh} | {", ".join(shapes)} | {layout.get(a, "?")} |')
P('')
P('`(int)` = one integer literal (values: 8 x310, 4 x4, 2, 16 (a64), 64, 256); `(expr)` = '
  '`aligned(4 * sizeof(__u64))` (`linux/rseq.h:54`, twice), inside the part-5 subset. `aligned` '
  'without argument, `mode`, `vector_size`, `ext_vector_type`, `transparent_union`, `ms_struct`, '
  '`gcc_struct`, `cleanup`, `format`, `nonnull`, `noreturn`, `visibility`, `section`, `weak`, '
  '`alias`, `nothrow`, `const`, `pure`, `malloc`, `warn_unused_result` and `__attribute` never occur '
  '(glibc\'s `__attribute_*__` macros all expand to nothing without `__GNUC__`).')
P('')
P('Positions (owner:place; U/H per target):')
P('')
P('| attribute @ position | x86 | a64 | example |')
P('|---|---|---|---|')
allpos = sorted({k for t in T for k in cats(t, 'attr|')})
for k in allpos:
    a, b = both(k)
    t = 'x86' if n('x86', k)[0] else 'a64'
    P(f'| `{k[5:]}` | {a} | {b} | {ex(t, k, 1, 70)} |')
P('')
P('Reading the table: `member:spec-after` is `__u64 __attribute__((aligned(8))) key;` (from the '
  '`__aligned_u64` typedef macro, `linux/bpf.h:1431`), i.e. inside the specifier list after the '
  'type specifier; `member:after-declarator` is `int x __attribute__((aligned(8)));` '
  '(`linux/can.h:133`); `after-struct-body` is `struct s {...} __attribute__((packed));`; '
  '`after-struct-keyword` is `struct __attribute__((packed)) S {` (a64 only, 5); '
  '`after-enum-body` is `enum {...} __attribute__((packed));` (`linux/usb/ch11.h:297`: packed enum '
  '=> **size 1**, a layout change on an enum); `obj:after-declarator` is cxl_mem.h\'s '
  '`static const char *const cxl_command_names[] __attribute__((__unused__)) = {...}`. '
  'No attribute appears on a parameter, a pointer declarator, inside a declarator\'s parentheses, '
  'on an enumerator, on a function declaration or definition, or before the specifiers.')
P('')

# --------------------------------------------------------------------------- keywords
P('## 2. Keywords, alternative spellings, special types')
P('')
P('Every token that is a C11 keyword, a GNU alternative keyword or a `__builtin*` name, outside '
  'function bodies (inside bodies in section 5). U/H x86 | a64, first position:')
P('')
P('| token | x86 U/H | a64 U/H | first |')
P('|---|---|---|---|')
kws = sorted({k for t in T for k in cats(t, 'kwtok|')}, key=lambda k: -n('x86', k)[0])
for k in kws:
    a, b = both(k)
    t = 'x86' if n('x86', k)[0] else 'a64'
    P(f'| `{k[6:]}` | {a} | {b} | {ex(t, k, 1)} |')
P('')
P('**Never present on Linux (either target):** asm labels (`asm`, `__asm`, `__asm__` outside '
  'bodies: 0), file-scope `asm`, `__typeof__`/`typeof`/`__typeof` (0), `_Static_assert` (0), '
  '`_Alignas` (0), `_Alignof` (0; `__alignof__` 4), `_Noreturn` (0), `_Thread_local`/`__thread` (0), '
  '`_Atomic` (0), `__restrict`/`__restrict__` (0; glibc gives C99 `restrict`, 745 uses), `__inline` '
  '(0), `__const`/`__signed`/`__volatile` (0), `__int128` keyword (0), `_Float16`/`__float128`/'
  '`__bf16`/`__fp16`/`_Decimal*` (0), `_Imaginary` (0), `_Generic` (0), `auto`/`register` (0), '
  '`__auto_type`, `__label__`, `__real__`/`__imag__` (0), `_Pragma` leftovers (0), `$` in '
  'identifiers (0), prefixed string or character literals (0), binary literals `0b` (0).')
P('')
P('Present special types: `_Bool` (215 x86 positions, curses/form/menu/ncurses + subc\'s stdbool '
  'users), `_Complex` (245, all in glibc `bits/cmathcalls.h` via complex.h, 1 header), '
  '`__int128_t` (x86 only: `bits/link.h:99` `__int128_t __glibc_unused1[4];` in `struct '
  'La_x86_64_retval`, 3 positions, 1 header: link.h), `__uint128_t` (a64 only: `asm/ptrace.h:96` '
  '`__uint128_t vregs[32]` and 261-268, `asm/sigcontext.h:81`, `sys/user.h:32`; 8 positions, 22 '
  'headers incl. signal.h, sys/wait.h, sys/param.h, resolv.h), `__builtin_va_list` (once, subc\'s `stdarg.h:7` `typedef __builtin_va_list '
  '__gnuc_va_list;`, reached by 19 headers per target), `long double` via `double` (glibc math), '
  '`_Float32`... as **typedef names** (see 0).')
P('')
P('`__extension__` positions: x86 ' + ', '.join(f'`{k[4:]}` {n("x86", k)[0]}/{n("x86", k)[1]}' for k in cats('x86', 'ext|'))
  + '; a64 ' + ', '.join(f'`{k[4:]}` {n("a64", k)[0]}/{n("a64", k)[1]}' for k in cats('a64', 'ext|'))
  + '. Only before a member declaration: ' + ex('x86', 'ext|member:lead', 2)
  + ' (glibc `bits/atomic_wide_counter.h:27` before an anonymous struct member; x86 '
  '`sys/user.h` has 40 `__extension__ unsigned long long int r15;`-style members). Never at file '
  'scope, inside specifiers or in expressions.')
P('')

# --------------------------------------------------------------------------- declarators
P('## 3. Declarations and declarator shapes')
P('')
P('| item | x86 U/H | a64 U/H | example |')
P('|---|---|---|---|')
items = [
    ('function declarations, extern', 'decl|func|extern'),
    ('function declarations, no storage class', 'decl|func|none'),
    ('`static inline` function definitions', 'decl|func|static|inline'),
    ('object declarations, extern', 'decl|obj|extern'),
    ('object definitions, static (with initializer)', 'decl|obj|static'),
    ('typedef declarators', 'decl|typedef|none'),
    ('tag-only declarations (`struct s {...};`, `struct s;`, `enum {...};`)', 'tag-only-declaration'),
    ('named struct definitions at file scope', 'tagdef|struct|file|named'),
    ('anonymous struct definitions at file scope (in typedefs)', 'tagdef|struct|file|anon'),
    ('union definitions at file scope, named / anon', None),
    ('struct definitions nested in a member, anon / named', None),
    ('union definitions nested in a member, anon / named', None),
    ('enum definitions named / anon', None),
    ('enum defined inside a struct member', 'tagdef|enum|member|anon'),
    ('enumerators', 'enumerator'),
    ('enumerator list with trailing comma', 'enum-trailing-comma'),
    ('member declarators', 'member-declarator'),
    ('anonymous struct members (C11)', 'anon-struct-member'),
    ('anonymous union members (C11)', 'anon-union-member'),
    ('tagged anonymous member (MS extension)', 'tagged-anon-member(ms-ext)'),
    ('bit-fields, named', 'bitfield'),
    ('bit-fields, unnamed (`int :32;`)', 'bitfield-unnamed'),
    ('bit-field width not a single literal', 'bitfield-width-not-literal'),
    ('flexible array members (`T a[];` last)', 'flexible-array-member'),
    ('zero-length arrays `T a[0]` (GNU)', 'zero-length-array'),
    ('member whose type is a struct ending in a FAM, in a struct (last member)', 'member-of-fam-struct-type|in-struct'),
    ('flexible array whose element type is a struct ending in a FAM', 'member-of-fam-struct-type|in-struct|as-array'),
    ('member whose type is a struct ending in a FAM, in a union', 'member-of-fam-struct-type|in-union'),
    ('empty struct `{}` (GNU)', 'empty-struct'),
    ('empty union `{}` (GNU)', 'empty-union'),
    ('stray `;` inside a struct (GNU)', 'extra-semi-in-record'),
    ('stray `;` at file scope', 'extra-semi-file-scope'),
    ('multi-dimensional arrays', None),
    ('function pointer typedefs `typedef R (*t)(...)`', 'funcptr|typedef'),
    ('function pointer objects `R (*p)(...)`', 'funcptr|obj'),
    ('function pointer members', 'funcptr|member'),
    ('declarator parentheses in members', 'declarator-parens|member|1'),
    ('arrays of function pointers', None),
    ('functions returning function pointers', None),
    ('function-pointer parameters `R (*)(...)`', 'param-funcptr'),
    ('parameters of function type (adjusted)', 'param-function-type'),
    ('K&R unprototyped declarations `f()`', None),
    ('`()` nested in a declarator', 'nested-unprototyped|typedef'),
    ('K&R identifier lists / definitions', None),
    ('variadic prototypes', 'variadic-prototype'),
    ('parameters, named / abstract', None),
    ('array parameters `T p[N]`', 'param-array|array[N]'),
    ('array parameters `T p[]`', 'param-array|array[]'),
    ('array parameters `[restrict]`', 'array-quals|param|restrict'),
    ('`[static N]`, `[const]`, `[*]`', None),
    ('VLA bound naming a parameter', 'vla-bound-names-param|param'),
    ('abstract declarators with parentheses in type names', 'type-name-nested-abstract'),
    ('implicit int', 'implicit-int'),
]
for label, k in items:
    if k:
        a, b = both(k)
        t = 'x86' if n('x86', k)[0] else 'a64'
        P(f'| {label} | {a} | {b} | {ex(t, k, 1, 80)} |')
        continue
    if label.startswith('union definitions nested'):
        ks = ['tagdef|union|member|anon', 'tagdef|union|member|named']
    elif label.startswith('union definitions'):
        ks = ['tagdef|union|file|named', 'tagdef|union|file|anon']
    elif label.startswith('struct definitions nested'):
        ks = ['tagdef|struct|member|anon', 'tagdef|struct|member|named']
    elif label.startswith('enum definitions'):
        ks = ['tagdef|enum|file|named', 'tagdef|enum|file|anon']
    elif label.startswith('multi'):
        ks = [k for k in sorted({k for t in T for k in cats(t, 'multidim-array|')})]
    elif label.startswith('arrays of function'):
        ks = sorted({k for t in T for k in cats(t, 'array-of-funcptr|')})
    elif label.startswith('functions returning'):
        ks = sorted({k for t in T for k in cats(t, 'func-returning-funcptr|')})
    elif label.startswith('K&R unprototyped'):
        ks = sorted({k for t in T for k in cats(t, 'kr-unprototyped-decl|')})
    elif label.startswith('K&R identifier'):
        ks = sorted({k for t in T for k in cats(t, 'kr-identifier-list|')}) + ['kr-definition']
    elif label.startswith('parameters, named'):
        ks = ['param-named', 'param-abstract']
    elif label.startswith('`[static'):
        ks = sorted({k for t in T for k in cats(t, 'array-quals|') if 'restrict' != k.split('|')[2]}) + \
             sorted({k for t in T for k in cats(t, 'array-star|')})
    if not ks:
        P(f'| {label} | 0 | 0 | |')
        continue
    xa = ' / '.join(f'{n("x86", k)[0]}/{n("x86", k)[1]}' for k in ks)
    xb = ' / '.join(f'{n("a64", k)[0]}/{n("a64", k)[1]}' for k in ks)
    exs = '; '.join(ex('x86' if n('x86', k)[0] else 'a64', k, 1, 60) for k in ks if n('x86', k)[0] or n('a64', k)[0])
    P(f'| {label} ({", ".join("`" + k + "`" for k in ks)}) | {xa} | {xb} | {exs} |')
P('')
# nesting
for t in T:
    out = T[t][0]
    mp = max(out, key=lambda o: o['maxparen'][0])
    mn = max(out, key=lambda o: o['maxnest'][0])
    mb = max(out, key=lambda o: o['maxbrace'][0])
    P(f'- **{t} nesting**: deepest declarator parentheses {mp["maxparen"][0]} '
      f'(`{short(mp["maxparen"][1][0])}:{mp["maxparen"][1][1]}`); deepest combined `( [ {{` nesting '
      f'in one external declaration outside bodies {mn["maxnest"][0]} '
      f'(`{short(mn["maxnest"][1][0])}:{mn["maxnest"][1][1]}`, an enumerator value made of macro '
      f'parentheses); deepest brace (record-in-record) nesting {mb["maxbrace"][0]} '
      f'(`{short(mb["maxbrace"][1][0])}:{mb["maxbrace"][1][1]}`).')
P('')
P('Declarator parentheses never exceed one level: only `(*name)(...)` (typedefs, 3 objects in '
  'argp.h, function-pointer parameters and members). No function returns a function pointer '
  '(glibc\'s `signal` is declared through the `__sighandler_t` typedef), no array of function '
  'pointers, multi-dimensional arrays only as members (53 x86), no `[static]`, `[*]` or qualifier other than `restrict` in '
  'array parameters, no parenthesized abstract declarator in a cast or sizeof.')
P('')

# --------------------------------------------------------------------------- expressions
P('## 4. Expressions in declarations')
P('')
P('Part 5 subset = literals, enumeration constants, unary/binary/conditional on integers, casts '
  'to integer types, `sizeof`/`_Alignof` of a type or of a subset expression; initializers and '
  'expression `typeof` are "not yet supported" wholesale. U/H = unique expressions / headers.')
P('')
ctxs = sorted({k.split('|')[1] for t in T for k in cats(t, 'expr|')})
P('| context | x86 ok | x86 not-yet | a64 ok | a64 not-yet | forms seen (U x86) |')
P('|---|---|---|---|---|---|')
for c in ctxs:
    fx = sorted(((n('x86', k)[0], k.split('|')[2]) for k in cats('x86', f'exprform|{c}|')), reverse=True)
    fy = {k.split('|')[2] for k in cats('a64', f'exprform|{c}|')}
    forms = ', '.join(f'{f} {u}' for u, f in fx)
    extra = fy - {f for u, f in fx}
    if extra:
        forms += '; a64 only: ' + ', '.join(sorted(extra))
    a1, a2 = both(f'expr|{c}|ok')
    b1, b2 = both(f'expr|{c}|NOTSUP')
    P(f'| `{c}` | {a1} | {b1} | {a2} | {b2} | {forms} |')
P('')
P('Examples: array bound `(1024 / (8 * sizeof(unsigned long int)))` (`bits/types/__sigset_t.h:7`, '
  '708 headers); `1024 / (8 * (int) sizeof(__fd_mask))` (`sys/select.h:67`, the only cast in an '
  'array bound); `(__alignof__(void *) < sizeof(short) ? sizeof(short) : __alignof__(void *))` '
  '(`asm-generic/siginfo.h:84`, the only `__alignof__` and conditional in bounds); the '
  'negative-size static-assert idiom `typedef char x[1 - 2*!!(sizeof(struct ...) != 128)]` '
  '(`linux/vbox_vmmdev_types.h:182`, 16 typedefs); enum values with casts '
  '`((__be32)((__u32)((((__u32)(0x00800000) & ...` (`linux/tcp.h:73`, byte-swap macros, 29) and '
  'character literals plus `sizeof(struct ...)` in ioctl encodings (`linux/android/binder.h:255`). '
  'Bit-field widths are always a single integer literal. No expression in a declaration uses: '
  'floating literals, floating arithmetic, casts to non-integer types, `__builtin_offsetof`, '
  'any call (`__builtin_*` or other), string literals (outside initializers), compound literals, '
  'statement expressions, the comma operator, assignment, `&`, `*`, `[]`, `.`, `->`, `_Generic`, '
  '`sizeof` of an expression, or an identifier that is not an enumerator, except the two '
  '"not yet" cases below.')
P('')
P('**Headers that hit "not yet supported" with the part-5 subset** (anything in a declaration '
  'outside function bodies):')
P('')
for t in T:
    out = T[t][0]
    bad = defaultdict(list)
    for o in out:
        cs = [k[len('notsup-ctx|'):] for k in o['ev'] if k.startswith('notsup-ctx|')]
        if cs:
            bad[tuple(sorted(cs))].append(o['header'])
    tot = sum(len(v) for v in bad.values())
    P(f'- {t}: **{tot} of {len(out)}**: ' + '; '.join(
        f'{", ".join("`" + c + "`" for c in k)}: ' + ', '.join(f'`{h}`' for h in sorted(v)) for k, v in bad.items()))
P('')
P('The causes: (1) glibc `regex.h:681` `regexec(..., size_t __nmatch, regmatch_t '
  '__pmatch[restrict __nmatch], int __eflags)` -- glibc\'s `_REGEX_NELTS(n)` gives a C99 compiler '
  'without `__STDC_NO_VLA__` a prototype bound naming a parameter (`[restrict __nmatch]`); reached '
  'by regex.h and the headers including it. (2) file-scope `static const` tables with '
  'initializers: x86 `asm/amd_hsmp.h:91` `static const struct hsmp_msg_desc hsmp_msg_desc_table[] '
  '= { {0, 0, HSMP_RSVD}, ... }` (enumerators and literals, 38 rows) and `linux/cxl_mem.h:62` '
  '`static const char *const cxl_command_names[] __attribute__((__unused__)) = { { "Invalid '
  'Command" }, ... }` (strings, each braced around a scalar). These are the only initializers in '
  'the corpus: no `extern` object has one, no other `static const` table.')
P('')
P('Enumeration constants beyond `int` (goal 6), computed with C\'s literal typing and usual '
  'arithmetic conversions (`sizeof` taken as 8; it only feeds the ioctl size field):')
P('')
for k in sorted({k for t in T for k in cats(t, 'enum-beyond-int|')}):
    a, b = both(k)
    P(f'- `{k.split("|")[1]}`: x86 {a}, a64 {b} enums: {ex("x86", k, 4, 110)}')
P('')
P('- No enumerator value is left unevaluated by that evaluator; no implicit `prev+1` crosses '
  '`INT_MAX`.')
P('')

# --------------------------------------------------------------------------- misc gnu
P('## 5. Function bodies, pragmas, other GNU syntax')
P('')
for t in T:
    out = T[t][0]
    fd = {}
    for o in out:
        for (f, l, name, kind, size, attrs) in o['fdefs']:
            fd[(f, l, name)] = (name, kind, size, attrs)
    sizes = sorted(v[2] for v in fd.values())
    kinds = Counter(v[1] for v in fd.values())
    files = Counter(short(k[0]) for k in fd)
    top = sorted(fd.items(), key=lambda kv: -kv[1][2])[:4]
    hdrs = len([o for o in out if o['fdefs']])
    P(f'- **{t} function definitions**: {len(fd)} unique, all `static __inline__`/`static inline` '
      f'by (file, line, name), reached by {hdrs} headers; body sizes in tokens: median '
      f'{sizes[len(sizes) // 2]}, max {sizes[-1]}, total {sum(sizes):,}. Files: '
      + ', '.join(f'`{f}` {c}' for f, c in files.most_common(8))
      + f'. Largest: ' + ', '.join(f'`{v[0]}` {v[2]} (`{short(k[0])}:{k[1]}`)' for k, v in top) + '.')
P('')
P('- Inside bodies (x86 U/H): ' + ', '.join(
    f'`{k[5:]}` {n("x86", k)[0]}/{n("x86", k)[1]}' for k in cats('x86', 'body:'))
  + ' (a64: ' + ', '.join(f'`{k[5:]}` {n("a64", k)[0]}/{n("a64", k)[1]}' for k in cats('a64', 'body:'))
  + '). The x86 asm statements are `__asm__("bswapl %0" : "=r" (val) : "0" (val));` in '
  '`asm/swab.h:10,31` (`__arch_swab32/64`, reached by 75 headers) and one in glibc '
  '`bits/platform/features.h:37`; `__builtin_constant_p` in `linux/swab.h`; '
  '`__builtin_offsetof` once in `linux/btrfs_tree.h:971`; `__func__` once (`libsync.h:125`). No '
  'statement expression, case range, label address, computed goto, nested function, `__label__` '
  'or `__auto_type`, in bodies or out. No function definition carries an attribute or asm label; '
  'no K&R definition.')
P('- `__builtin_va_list`: one use, subc\'s `stdarg.h:7` (typedef), 19 headers per target. '
  '`__builtin_offsetof`: none outside a body.')
P('- `#pragma` lines in the output (all `pack`, all between declarations, none inside a record): '
  'x86 ' + ', '.join(f'`{k.split("|")[1]}` {n("x86", k)[0]}/{n("x86", k)[1]}' for k in cats('x86', 'pragma|'))
  + ' (`asm/amd_hsmp.h:8` pack(4)...pack(), `linux/cciss_defs.h:54` pack(1), '
  '`linux/batadv_packet.h:193` pack(2)); a64 '
  + ', '.join(f'`{k.split("|")[1]}` {n("a64", k)[0]}/{n("a64", k)[1]}' for k in cats('a64', 'pragma|'))
  + '. No `push`/`pop` forms. `_Pragma` leftovers: 0.')
P('- Attributes in odd places: only `struct __attribute__((packed)) name {` (a64 '
  '`linux/virtio_pci.h:243`, 5 positions in 1 header) and `enum {...} __attribute__((packed))` '
  '(`linux/usb/ch11.h:297`).')
P('')

P('## 6. What to expect from the macOS SDK (not measured; no SDK on this machine)')
P('')
P('subc says GCC 4.2.1 (`__GNUC__` 4, `__GNUC_MINOR__` 2) and answers 0 to every `__has_feature`/'
  '`__has_extension`/`__has_attribute`/`__has_builtin`. From the structure of Apple\'s '
  '`sys/cdefs.h`, `Availability*.h`, `os/base.h` and the `_types`/`_structs` headers, expect the '
  'SDK output to differ from Linux\'s in kind, not just volume. To be confirmed by running '
  '`analyze.py` on the Mac (it takes any `subc -E` output; the gist channel can carry it):')
P('')
P('- **Asm labels everywhere on functions:** `__DARWIN_ALIAS(f)`, `__DARWIN_ALIAS_C(f)`, '
  '`__DARWIN_INODE64(f)`, `__DARWIN_EXTSN(f)`, `__DARWIN_1050(f)` all become '
  '`__asm("_" "f" "$SUFFIX")` (adjacent string literals; x86-64 gets `$INODE64` on the '
  'stat/readdir family and `$DARWIN_EXTSN`, arm64 mostly bare `"_f"`), after the function '
  'declarator and often followed by attributes (`... __DARWIN_ALIAS(x) __attribute__((...));`) '
  'or by more availability macros. Spelling `__asm`, rarely `__asm__`. The parser must take the label before '
  'and between attribute specifiers after any declarator of a declaration, not only functions.')
P('- **GNU attributes from cdefs.h with GCC 4.2.1:** `__dead2` = `__attribute__((__noreturn__))`, '
  '`__pure2` = `__attribute__((__const__))`, `__unused`, `__used`, `__deprecated` (plain: the '
  '`deprecated("msg")` form is gated on GCC >= 4.5 or `__has_extension`, so expect no string '
  'argument), `__printflike(f,a)` = `__attribute__((__format__ (__printf__, f, a)))`, '
  '`__printf0like` (`__printf0__`), `__scanflike`, `__strftimelike` (`__strftime__`, f, 0), '
  '`__result_use_check` = `__warn_unused_result__`, `__header_always_inline` = `inline '
  '__attribute__((__always_inline__))`, `__unavailable`; `__alloc_size`, `__cold`, '
  '`__not_tail_called`, `__attribute__((availability(...)))`, `swift_*`, `enum_extensibility`, '
  '`__counted_by`/bounds-safety and nullability all gated on `__has_attribute`/`__has_feature` -> '
  'absent. Legacy `__OSX_AVAILABLE_*` may still yield `__attribute__((weak_import))` / '
  '`__attribute__((deprecated))` depending on the deployment target. `os/base.h`/dispatch add '
  '`visibility("default")`, `__nothrow__`, `__nonnull__` with and without integer lists, '
  '`__malloc__`, `__sentinel__`, `__pure__`, `__const__`, `__noinline__`, `__always_inline__`. '
  'So attribute arguments include identifiers (`__printf__`), string literals (`"default"`), '
  'integer lists, and nothing that needs more than the part-5 subset. Positions: before the '
  'specifiers (`__attribute__((visibility("default"))) extern ...` via `OS_EXPORT`/'
  '`DISPATCH_EXPORT`), after the function declarator, after an asm label, and on records.')
P('- **Layout attributes:** `__attribute__((__aligned__(N)))` / `__attribute__((aligned(16)))` on '
  'thread-state records (arm64 `__darwin_arm_neon_state64` with `__uint128_t __v[32]`; x86-64 '
  'AVX/AVX-512 states), `__attribute__((__packed__))` on a few records, `#pragma pack(push, N)` / '
  '`pack(pop)` and `pack(4)` in Mach and some BSD headers (the Linux corpus never uses push/pop). '
  'No `mode`, `vector_size` or `ext_vector_type` expected: `simd/` checks `__has_attribute('
  '__ext_vector_type__)` and turns itself off; Clang\'s intrinsics headers are not in the SDK.')
P('- **Alternative keywords:** `__inline` (much, from `__header_inline`/`_ctype.h`), `__restrict` '
  '(cdefs maps it to `restrict` only for non-GNU C99; with `__GNUC__` the GNU keyword is likely to '
  'survive, so expect thousands), `__const`, `__signed`, `__volatile` possible; `__typeof__` and '
  '`__extension__` mostly in macros, so rare in output. Binary constants `0b...` in `Spatial/` '
  '(the design records this). `_Static_assert` and `_Alignas` rare. Blocks (`^`) hidden: '
  '`__BLOCKS__` undefined. `__darwin_va_list` = `__builtin_va_list` (`char *` on arm64).')
P('- **Inline bodies:** `_ctype.h`, `libkern/_OSByteOrder.h` (`__builtin_constant_p`, '
  'possibly `__asm__` byte swaps on x86-64 since `__has_builtin` answers 0), '
  '`math.h` classification inlines, `sys/_types/_fd_def.h` (`__darwin_check_fd_set_overflow` '
  'with `__attribute__((__weak_import__))`). More and larger than Linux\'s 377.')
P('')

P('## 7. Consequences for the part-5 plan')
P('')
P('1. On Linux the part-5 subset of expressions covers every declaration of 1176/1180 (x86) and '
  '1145/1148 (a64) corpus headers. The rest need part 6: a prototype bound naming a parameter '
  '(`regex.h`, `re_comp.h`) and file-scope `static const` initializers (`asm/amd_hsmp.h` x86, '
  '`linux/cxl_mem.h`), which also need brace-enclosed scalar initializers (`{ "str" }`) and '
  'enumerators in initializers.')
P('2. Every C11 feature Linux exercises: anonymous struct/union members (348 x86), flexible array '
  'members (260), bit-fields incl. unnamed `int :32` (`bits/timex.h`), enums with trailing comma, '
  'variadic prototypes, `restrict` in `[]` parameters, function-pointer typedefs/params, '
  '`_Bool`, `_Complex` (complex.h only), `long double`. Never: `_Static_assert`, `_Alignas`, '
  '`_Alignof`, `_Noreturn`, `_Thread_local`, `_Atomic`, `_Generic`, K&R forms (z3\'s are '
  'outside the corpus), unprototyped declarations (one nested `()` in `sudo_plugin.h:99`).')
P('3. GNU extensions Linux needs (goal 6, all Clang-silent in system headers): `__attribute__` '
  '`packed`, `aligned(N)`, `packed, aligned(N)` together, `may_alias`, `deprecated`, `unused`, at '
  'the positions of section 1 (record/enum body end, after `struct`, in the specifier list after '
  'the type, after a member or object declarator before `=`); a **packed enum** (size 1); '
  '`__extension__` before member declarations; `__inline__`, `__signed__`, `__volatile__`, '
  '`__alignof__`; zero-length arrays (22); empty structs (20 x86 / 9 a64, incl. '
  '`__DECLARE_FLEX_ARRAY`\'s `struct { } __empty_x;`); a stray `;` in a struct (`linux/nfc.h:280`); '
  'a FAM struct as last member of a struct (3), as element of a flexible array (7) and as union '
  'member (19); enums beyond `int` (19 enums: 15 fit `unsigned int`, 2 need `long`, 2 need '
  '`unsigned long`); `#pragma pack(N)`/`pack()` with N in {1, 2, 4}; `__int128_t` (x86 link.h) / '
  '`__uint128_t` (a64, 22 headers); `__builtin_va_list` (19 headers).')
P('4. Things the token stream/keyword table must **not** do: make `_Float32`, `_Float64`, '
  '`_Float32x`, `_Float64x`, `_Float128` keywords (glibc typedefs them for subc).')
P('5. Asm labels, `__typeof__`, `__restrict`, `__inline`, `__const`, attributes on functions and '
  'parameters, attribute arguments that are identifiers or strings: none on Linux; all come from '
  'the macOS SDK (section 6), so their tests must be synthetic until the Mac run.')
P('6. Parser limits: declarator parentheses depth 1, record nesting 5 braces, expression '
  'parenthesis nesting up to ~31 in an enumerator value (`linux/comedi.h:1043`); a nesting limit '
  'of 256 (Clang\'s bracket depth default) leaves wide margin.')
P('7. Function definitions to skip: 359 x86 / 353 a64 distinct `static inline` bodies (10-12% of tokens), '
  'up to 423 tokens, containing `__asm__` statements (x86) and `__builtin_constant_p`; brace '
  'matching suffices.')

open(f'{R}/corpus.md', 'w').write('\n'.join(L) + '\n')
print('written', len(L))
