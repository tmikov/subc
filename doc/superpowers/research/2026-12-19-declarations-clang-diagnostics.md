# Clang 18 declaration diagnostics: catalog for subc stage 1

Measured with Ubuntu clang 18.1.3: `clang -std=c11 -fsyntax-only --target=x86_64-linux-gnu`
(other flags/targets noted per case). The .td names come from llvmorg-18.1.3
`DiagnosticSemaKinds.td`, `DiagnosticParseKinds.td`, `DiagnosticCommonKinds.td`,
`DiagnosticLexKinds.td` (copies in /tmp/p5research/decl-work/td and /tmp/p4research/llvm). The parser
sources quoted (Parser.cpp, ParseDecl.cpp, ParseDeclCXX.cpp) are in /tmp/p5research/decl-work/src.
Raw case inputs: /tmp/p5research/decl-work/cases/*.txt. Regenerate a section with
`python3 /tmp/p5tools/run.py /tmp/p5research/decl-work/cases/sN.txt out.md` (tools in /tmp/p5tools).

## Legend

Each case: the input (file `t.c`), Clang's default output (`t.c:LINE:COL:` is the caret
position; the source and caret lines are dropped), `fix-it:{l:c-l:c}:"text"` lines (from
`-fdiagnostics-parseable-fixits`), then `-pedantic adds:` (only the extra lines) or `-pedantic:
same.`, then `-pedantic-errors makes errors of:` (the warnings that become errors), then any extra
runs, then `AST:` (from `-Xclang -ast-dump`, depth 2, addresses and ranges removed): what each
declaration became after recovery. `invalid` marks a declaration Sema flagged as invalid; `prev`
means it was linked to an earlier declaration as a redeclaration.

`<name:Kind>` after a line is the .td diagnostic (matched by text; where one text belongs to
several defs, the kind was settled from the observed behaviour). The kinds:
- `Error`: always an error.
- `Warning`: a warning, on by default unless the .td says `DefaultIgnore`. `-pedantic-errors` leaves it alone.
- `ExtWarn`: an extension warning, on by default. `-pedantic-errors` makes it an error. `__extension__` does NOT silence it.
  `DefaultError` ExtWarns (implicit int) are errors by default and can be lowered with `-Wno-<group>`.
- `Extension`: off by default. `-pedantic` turns it on as a warning, `-pedantic-errors` as an error.
  `__extension__` silences it. With no group, Clang prints it as `[-Wpedantic]`.

`__extension__` rule, from DiagnosticIDs.cpp (verified in 6.13, 6.14, 6.18):
`if (Diag.AllExtensionsSilenced && IsExtensionDiag && !EnabledByDefault) return Ignored;`. It
silences only the `Extension` kind (extensions that are off by default), for the whole external
declaration that follows it (ExtensionRAIIObject in ParseExternalDeclaration, also before struct
members and inside expressions). It does not silence `ExtWarn` (for example `declaration does not
declare anything`, `field ... not at the end of a struct`, duplicate `signed`, implicit int), nor
any `Warning` or `Error`. It is not accepted before a parameter (6.19: `expected parameter declarator`).

## Summary of Clang's recovery strategy (observed, checked against the parser source)

1. **File scope** (Parser::ParseExternalDeclaration):
   - A stray `}` gives `extraneous closing brace ('}')` (err_extraneous_closing_brace). Only the
     brace is consumed and parsing resumes, so `}}` gives two errors (7.10).
   - `+` or `-` gives `expected external declaration`. Only that token is consumed, and the rest
     is parsed afresh: `+ 1 2 3;` gives a second error, `expected identifier or '('`, at `1` (7.29).
   - Any other token that cannot start a declaration (`)`, `5`, `{`, `,`, `return`, `if`,
     `else`, `[`) is parsed as a declaration with no specifiers. The declarator fails with
     `expected identifier or '('` (err_expected_either) at that token, and
     **SkipMalformedDecl** runs. It skips to the next `;` and consumes it, skipping
     `( )` and `[ ]` pairs whole. On a `{` it skips the braced block, then takes an optional
     `;`, and stops. It stops (without consuming) at an unmatched `}` or at EOF. One
     diagnostic per mistake (7.06, 7.07, 7.19, 7.22, 7.35).
2. **After a declarator** (ParseDeclGroup):
   - Missing `;`: `expected ';' after top level declarator`
     (err_invalid_token_after_toplevel_declarator). The caret is at the **end of the previous
     token** (ExpectAndConsume uses `getLocForEndOfToken(PrevTokLocation)`), with a fix-it that
     inserts `;`.
     - If the bad token is `:` or `,` (IsCommonTypo for `;`), the diagnostic is at that token
       instead, with a replacement fix-it, and the token is consumed as if it were `;` (7.33).
     - Then, if the current token **can start declaration specifiers** (a type keyword,
       storage class, qualifier, `struct`, a typedef name), parsing continues as though the
       `;` were there and no tokens are lost: `int a = 1 int b = 2;` declares both (7.16).
       Otherwise SkipMalformedDecl runs: `int a b;` drops `b`, and `int d = 1 2;` skips to `;` (7.05).
   - `,` at the end of a line followed by a token that cannot start a declarator gives
     `expected ';' at end of declaration` (err_expected_semi_declaration) at the comma, with a
     fix-it that replaces it by `;`, and the group ends (7.32).
   - `)` or `]` directly before `;` gives `extraneous ')' before ';'`
     (err_extraneous_token_before_semi) with a removal fix-it. Both tokens are consumed and the
     declaration stays valid (7.08, 7.09, 7.18).
   - A function declarator followed by anything that is not `;`, `,`, `=`, `{`, `__asm__`,
     `__attribute__` or a declaration specifier gives `expected function body after function
     declarator` (err_expected_fn_body), then SkipUntil(`;`). The declaration is dropped from
     the AST (7.08 `int f(int));`, 7.27).
3. **Tag definitions** (ParseClassSpecifier): after the `}` of a struct, union or enum, a token
   outside the follow set gives `expected ';' after struct` (or `union`, `enum`;
   err_expected_after) at the end of the `}`, with an insertion fix-it. The follow set is `;`,
   `*`, identifier, `(`, `[`, `,`, `)`, `:` (bit-field), `__attribute__`, qualifiers and storage
   classes not followed by a type specifier, and `}` in C. Clang then **synthesizes a `;`
   token**, so the next declaration parses normally (7.01, 7.30, 1.10).
   - An identifier followed by an identifier or `*` gets the same error, through
     DiagnoseMissingSemiAfterTagDefinition, without a fix-it (7.31: `struct T {...}` then `foo y;`).
   - An identifier alone on the next line is taken as a declarator: `struct S {...}` then `x;`
     declares `x` of type `struct S` with no diagnostic (7.31).
4. **Struct bodies** (ParseStructUnionBody):
   - A missing `;` before `}` is the ExtWarn `expected ';' at end of declaration list`
     (ext_expected_semi_decl_list, no group, on by default, an error under `-pedantic-errors`).
   - A missing `;` before anything else is the Error of the same text
     (err_expected_semi_decl_list), at the end of the previous token. Clang then skips to the
     next `;` (consumed) or stops before `}`.
   - A member that starts with a non-type token (`5;`, `+ d;`) gives **three errors**: `type
     name requires a specifier or qualifier` and `expected member name or ';' after declaration
     specifiers` at the token, then `expected ';' at end of declaration list` at the end of the
     previous token (7.11). The struct is marked invalid; the members after it are kept.
   - A type with no declarator is the ExtWarn `declaration does not declare anything`.
   - A stray `;` is the Extension `extra ';' inside a struct`.
5. **Brackets** (BalancedDelimiterTracker): a missing `)`, `]` or `}` gives `expected ')'`
   (or `']'`, `'}'`) at the current token, or at the EOF position, plus `note: to match this
   '('` at the opener. The declaration usually survives with what was parsed (7.08 `int g(int
   x;`, 7.13, 7.14, 7.25).
   - In a parameter list, a token that cannot start a parameter gives `expected parameter
     declarator` and then `expected ')'` + note at the same token, and the function becomes
     unprototyped `T ()` (7.17).
6. **Sema recovery**: an invalid declaration stays in the AST, flagged invalid, usually with a
   repaired type.
   - Unknown type name: the type becomes `int` and the declaration is invalid (1.14).
   - Bad array or function types (negative size, too large, array of functions, function
     returning a function or an array, array of incomplete type): the type becomes `int` or
     the inner type, and the declaration is invalid (2.01–2.08).
   - Specifier conflicts: the later specifier is dropped. `short long` gives short, `long
     short` long, `signed unsigned` int, `unsigned signed` unsigned, `long long long` long long,
     `char double` char, `long float` long, `long long double` long long, `unsigned float`
     float, `_Imaginary double` double, `long __int128` long.
   - Two storage classes: the second is dropped (`static extern` is static). `typedef static`
     is a typedef.
   - `inline` or `_Noreturn` on a non-function: dropped, and the declaration stays valid.
   - `auto` or `register` at file scope: the declaration is invalid.
   - Conflicting redeclaration: the new declaration is invalid and **not** linked (no `prev`),
     so the first one stays in force. Redefinition with an initializer: the new declaration is
     invalid but linked.
   - Tag redefinition: the second body becomes an anonymous invalid struct (3.08).
   - Wrong tag keyword: `union S u` keeps `struct S` (printed `'union S':'struct S'`), but an
     enum used as a struct makes a new anonymous invalid struct (3.09).
7. **One mistake, one diagnostic** holds almost everywhere. The multi-diagnostic cases seen:
   - a bad struct member (three errors);
   - `void f(1);` (two errors and a note);
   - `int (;` (two errors and a note);
   - an unclosed `struct S {` at EOF (`expected '}'`, then `expected ';' after struct`);
   - the K&R-style `int h(void) int a; {...}` (two errors).
8. **Error limit**: the driver passes `-ferror-limit 19` to cc1 (`clang -###`), so 19 errors
   are shown. The 20th is replaced by `fatal error: too many errors emitted, stopping now
   [-ferror-limit=]`, which has no location, and compilation stops. The caret-mode summary
   counts the fatal error: `20 errors generated.`
   - Notes attached to shown errors are printed. Warnings do not count; with `-Werror` they do.
   - `-ferror-limit=N`: N errors, then the fatal error. `-ferror-limit=0`: no limit.
9. **Bracket depth**: at most 256 nested `(`, `[` and `{`, counted together over every
   parser-tracked delimiter (declarators, parameter lists, struct bodies, initializers,
   expressions). The 257th opener gives `fatal error: bracket nesting level exceeded maximum of
   256` (err_bracket_depth_exceeded, DefaultFatal) and `note: use -fbracket-depth=N to increase
   maximum nesting level` at the same location, and nothing after it is reported.
   - Declarators have no other limit: 100000 `*` gives only `warning: stack nearly exhausted;
     compilation time may suffer, and crashes due to stack overflow are likely
     [-Wstack-exhausted]` at 1:1.

## Quick table: GNU/C2x extensions and other non-error diagnostics in declarations

| Construct | Text | .td (kind) | Flag | Default | -pedantic | -pedantic-errors | `__extension__` |
|---|---|---|---|---|---|---|---|
| `_Complex int` | complex integer types are a GNU extension | ext_integer_complex (Extension) | -Wgnu-complex-integer | silent | warning | error | silenced |
| `_Complex x;` | plain '_Complex' requires a type specifier; assuming '_Complex double' | ext_plain_complex (ExtWarn) | none | warning | warning | error | kept |
| `T a[0]` | zero size arrays are an extension | ext_typecheck_zero_array_size (Extension) | -Wzero-length-array | silent | warning | error | silenced |
| `struct E {};` | empty struct is a GNU extension (union: empty union) | ext_empty_struct_union (Extension) | -Wgnu-empty-struct | silent | warning | error | silenced |
| `struct B { int : 0; };` | struct without named members is a GNU extension | ext_no_named_members_in_struct_union (Extension) | -Wgnu-empty-struct | silent | warning | error | silenced |
| FAM struct as last member | 'last' may not be nested in a struct due to flexible array member | ext_flexible_array_in_struct (Extension) | -Wflexible-array-extensions | silent | warning | error | silenced |
| FAM struct not last | field 'x' with variable sized type 'struct F' not at the end of a struct or class is a GNU extension | ext_variable_sized_type_in_struct (ExtWarn) | -Wgnu-variable-sized-type-not-at-end | **warning** | warning | error | kept |
| array of FAM struct | 'struct F' may not be used as an array element due to flexible array member | ext_flexible_array_in_array (Extension) | -Wflexible-array-extensions | silent | warning | error | silenced |
| initializing a FAM | flexible array initialization is a GNU extension (+ note: initialized flexible array member 'f' is here) | ext_flexible_array_init (Extension) | -Wgnu-flexible-array-initializer | silent | warning | error | silenced |
| enumerator outside int | ISO C restricts enumerator values to range of 'int' (2147483648 is too large) / (-2147483649 is too small) | ext_enum_value_not_int (Extension) | [-Wpedantic] | silent | warning | error | silenced |
| implicit increment past int | overflow in enumeration value | warn_enum_value_overflow (Warning) | none | warning | warning | warning | kept |
| increment past largest type | incremented enumerator value N is not representable in the largest integer type | ext_enumerator_increment_too_large (ExtWarn) | -Wenum-too-large | warning | warning | error | kept |
| `enum E;` (any reference before definition) | ISO C forbids forward references to 'enum' types | ext_forward_ref_enum (Extension) | [-Wpedantic] | silent | warning | error | silenced |
| `0b101` | binary integer literals are a GNU extension | ext_binary_literal (Extension, Lex) | -Wgnu-binary-literal | silent | warning | error | silenced |
| GNU-folded ICE (enum, bit-field, `_Static_assert`) | expression is not an integer constant expression; folding it to a constant is a GNU extension (+ note: this conversion is not allowed in a constant expression) | ext_expr_not_ice (Extension) | -Wgnu-folding-constant | silent | warning | error | silenced |
| GNU-folded array size at file scope | variable length array folded to constant array as an extension | ext_vla_folded_to_constant (ExtWarn) | -Wgnu-folding-constant | **warning** | warning | error | kept |
| GNU-folded `_Alignas` | 'aligned' attribute requires integer constant (+ note) | err_aligned_attribute_argument_not_int | none | **error** | | | |
| `struct T;` / `TD;` as a member | declaration does not declare anything | ext_no_declarators (ExtWarn) | -Wmissing-declarations | warning | warning | error | kept |
| same with -fms-extensions | anonymous structs are a Microsoft extension | ext_ms_anonymous_record (ExtWarn) | -Wmicrosoft-anon-tag | warning | | | |
| anonymous struct/union, C99 | anonymous structs are a C11 extension / anonymous unions are a C11 extension | ext_c11_anonymous_struct / ext_anonymous_union (Extension) | -Wc11-extensions | silent | warning | error | silenced |
| same typedef twice, C99 or C89 | redefinition of typedef 'T' is a C11 feature (+ note previous definition) | ext_redefinition_of_typedef (ExtWarn) | -Wtypedef-redefinition | warning | warning | error | kept |
| unnamed parameter in a definition | omitting the parameter name in a function definition is a C23 extension | ext_parameter_name_omitted_c23 (ExtWarn) | -Wc23-extensions | warning | warning | error | kept |
| `_Static_assert(e)` | '_Static_assert' with no message is a C23 extension (fix-it `, ""`) | ext_c_static_assert_no_message (ExtWarn) | -Wc23-extensions | warning | warning | error | kept |
| `const const` / `inline inline` / `_Noreturn _Noreturn` | duplicate 'const' declaration specifier | warn_duplicate_declspec (Warning) | -Wduplicate-decl-specifier | warning | warning | warning | kept |
| `signed signed`, `static static`, `_Thread_local` twice | duplicate 'signed' declaration specifier (+ removal fix-it) | ext_warn_duplicate_declspec (ExtWarn) | -Wduplicate-decl-specifier | warning | warning | error | kept |
| `f()` declaration | a function declaration without a prototype is deprecated in all versions of C (fix-it `void`) | warn_strict_prototypes (Extension) | -Wstrict-prototypes | silent | warning | error | silenced |
| K&R definition | a function definition without a prototype is deprecated in all versions of C and is not supported in C23 | warn_non_prototype_changes_behavior (Warning) | -Wdeprecated-non-prototype | warning | warning | warning | kept |
| `;` at file scope | extra ';' outside of a function | ext_extra_semi (Extension) | -Wextra-semi | silent | warning | error | silenced |
| `;;` in a struct | extra ';' inside a struct | ext_extra_semi (Extension) | -Wextra-semi | silent | warning | error | silenced |
| missing `;` before `}` | expected ';' at end of declaration list | ext_expected_semi_decl_list (ExtWarn) | none | warning | warning | error | kept |
| attribute after the declarator of a definition | GCC does not allow 'noinline' attribute in this position on a function definition | warn_attribute_on_function_definition (Warning) | -Wgcc-compat | warning | warning | warning | kept |
| unknown attribute | unknown attribute 'foo' ignored | warn_unknown_attribute_ignored (Warning) | -Wunknown-attributes | warning | | | |
| `packed` on a non-record | 'packed' attribute ignored | warn_attribute_ignored (Warning) | -Wignored-attributes | warning | | | |
| asm label after the definition | attribute declaration must precede definition (+ note previous definition) | warn_attribute_precede_definition (Warning) | -Wignored-attributes | warning; the label is dropped | | | |
| implicit int | type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int (fix-it `int`) | ext_missing_type_specifier (ExtWarn, DefaultError) | -Wimplicit-int | **error** (silent in -std=c89; a warning with -Wno-error=implicit-int; silent with -Wno-implicit-int; still an error with `-w`) | error | error | kept |
| C11 keywords in C99 | '_Thread_local' is a C11 extension (also `_Noreturn`, `_Static_assert`) | ext_c11_feature (Extension) | -Wc11-extensions | silent | warning | error | silenced |
| C99 features in C89 | 'long long' is an extension when C99 mode is not enabled; '_Bool' is a C99 extension; static array size is a C99 feature; commas at the end of enumerator lists are a C99-specific feature | ext_c99_longlong, ext_c99_feature, ext_c99_array_usage, ext_enumerator_list_comma_c (Extension) | -Wlong-long, -Wc99-extensions | silent | warning | error | silenced |

Silent even under `-pedantic-errors`: GNU alternative keywords (`__inline`, `__restrict__`,
`__const`, `__signed__`, `__volatile__`, `__typeof__`, `__alignof__`), `__attribute__` in every
GNU position, asm labels, `__int128`/`__int128_t`/`__uint128_t`, bit-fields of type `char`,
`long`, `long long`, enum, anonymous struct/union in C11, `__builtin_offsetof`. Note that in
`-std=c11` (unlike gnu11) plain `typeof` is not a keyword (6.15: `expected function body after
function declarator`).

## 1. Declaration specifiers

#### 1.01 int int
```c
int int x;
```
```
t.c:1:5: error: cannot combine with previous 'int' declaration specifier  <err_invalid_decl_spec_combination:Error>
```
-pedantic: same.
AST:
```
VarDecl col:9 x 'int'
```

#### 1.02 long long long
```c
long long long x;
```
```
t.c:1:11: error: cannot combine with previous 'long long' declaration specifier  <err_invalid_decl_spec_combination:Error>
```
-pedantic: same.
AST:
```
VarDecl col:16 x 'long long'
```

#### 1.03 short long / long short
```c
short long a;
long short b;
```
```
t.c:1:7: error: cannot combine with previous 'short' declaration specifier  <err_invalid_decl_spec_combination:Error>
t.c:2:6: error: cannot combine with previous 'long' declaration specifier  <err_invalid_decl_spec_combination:Error>
```
-pedantic: same.
AST:
```
VarDecl col:12 a 'short'
VarDecl col:12 b 'long'
```

#### 1.04 signed unsigned / unsigned signed
```c
signed unsigned a;
unsigned signed b;
```
```
t.c:1:8: error: cannot combine with previous 'signed' declaration specifier  <err_invalid_decl_spec_combination:Error>
t.c:2:10: error: cannot combine with previous 'unsigned' declaration specifier  <err_invalid_decl_spec_combination:Error>
```
-pedantic: same.
AST:
```
VarDecl col:17 a 'int'
VarDecl col:17 b 'unsigned int'
```

#### 1.05 unsigned float, signed double, unsigned _Bool, signed void
```c
unsigned float a;
signed double b;
unsigned _Bool c;
signed void *d;
```
```
t.c:1:1: error: 'float' cannot be signed or unsigned  <err_invalid_sign_spec:Error>
t.c:2:1: error: 'double' cannot be signed or unsigned  <err_invalid_sign_spec:Error>
t.c:3:1: error: '_Bool' cannot be signed or unsigned  <err_invalid_sign_spec:Error>
t.c:4:1: error: 'void' cannot be signed or unsigned  <err_invalid_sign_spec:Error>
```
-pedantic: same.
AST:
```
VarDecl col:16 a 'float'
VarDecl col:15 b 'double'
VarDecl col:16 c '_Bool'
VarDecl col:14 d 'void *'
```

#### 1.06 char double, float int, double long double, long double (ok), long float
```c
char double a;
float int b;
long double long c;
long float d;
```
```
t.c:1:6: error: cannot combine with previous 'char' declaration specifier  <err_invalid_decl_spec_combination:Error>
t.c:2:7: error: cannot combine with previous 'float' declaration specifier  <err_invalid_decl_spec_combination:Error>
t.c:3:1: error: 'long long double' is invalid  <err_invalid_width_spec:Error>
t.c:4:1: error: 'long float' is invalid  <err_invalid_width_spec:Error>
```
-pedantic: same.
AST:
```
VarDecl col:13 a 'char'
VarDecl col:11 b 'float'
VarDecl col:18 c 'long long'
VarDecl col:12 d 'long'
```

#### 1.07 _Complex int (GNU), _Complex alone, _Complex char, unsigned _Complex
```c
_Complex int a;
_Complex b;
_Complex unsigned char c;
_Complex long double d;
```
```
t.c:2:1: warning: plain '_Complex' requires a type specifier; assuming '_Complex double'  <ext_plain_complex:ExtWarn>
      fix-it:{2:9-2:9}:" double"
```
-pedantic adds:
```
t.c:1:10: warning: complex integer types are a GNU extension [-Wgnu-complex-integer]  <ext_integer_complex:Extension>
t.c:3:19: warning: complex integer types are a GNU extension [-Wgnu-complex-integer]  <ext_integer_complex:Extension>
```
-pedantic-errors makes errors of: `1:10 complex integer types are a GNU extension [-Wgnu-complex-integer]`; `3:19 complex integer types are a GNU extension [-Wgnu-complex-integer]`
AST:
```
VarDecl col:14 a '_Complex int'
VarDecl col:10 b '_Complex double'
VarDecl col:24 c '_Complex unsigned char'
VarDecl col:22 d '_Complex long double'
```

#### 1.08 _Imaginary
```c
_Imaginary double a;
```
```
t.c:1:1: error: imaginary types are not supported  <err_imaginary_not_supported:Error>
```
-pedantic: same.
AST:
```
VarDecl col:19 a 'double'
```

#### 1.09 duplicate signed / unsigned / short
```c
signed signed int a;
unsigned unsigned b;
short short c;
```
```
t.c:1:8: warning: duplicate 'signed' declaration specifier [-Wduplicate-decl-specifier]  <ext_warn_duplicate_declspec:ExtWarn>
      fix-it:{1:8-1:15}:""
t.c:2:10: warning: duplicate 'unsigned' declaration specifier [-Wduplicate-decl-specifier]  <ext_warn_duplicate_declspec:ExtWarn>
      fix-it:{2:10-2:19}:""
t.c:3:7: warning: duplicate 'short' declaration specifier [-Wduplicate-decl-specifier]  <ext_warn_duplicate_declspec:ExtWarn>
      fix-it:{3:7-3:13}:""
```
-pedantic: same.
-pedantic-errors makes errors of: `1:8 duplicate 'signed' declaration specifier [-Wduplicate-decl-specifier]`; `2:10 duplicate 'unsigned' declaration specifier [-Wduplicate-decl-specifier]`; `3:7 duplicate 'short' declaration specifier [-Wduplicate-decl-specifier]`
AST:
```
VarDecl col:19 a 'int'
VarDecl col:19 b 'unsigned int'
VarDecl col:13 c 'short'
```

#### 1.10 int with typedef name, typedef name twice, struct + int
```c
typedef int T;
int T2 = 0;
unsigned T a;
T T b;
T int c;
struct S { int m; } int d;
```
```
t.c:3:10: error: redefinition of 'T' as different kind of symbol  <err_redefinition_different_kind:Error>
t.c:1:13: note: previous definition is here  <note_previous_definition:Note>
t.c:3:11: error: expected ';' after top level declarator  <err_invalid_token_after_toplevel_declarator:Error>
      fix-it:{3:11-3:11}:";"
t.c:4:3: error: redefinition of 'T' as different kind of symbol  <err_redefinition_different_kind:Error>
t.c:1:13: note: previous definition is here  <note_previous_definition:Note>
t.c:4:4: error: expected ';' after top level declarator  <err_invalid_token_after_toplevel_declarator:Error>
      fix-it:{4:4-4:4}:";"
t.c:5:3: error: cannot combine with previous 'type-name' declaration specifier  <err_invalid_decl_spec_combination:Error>
t.c:6:20: error: expected ';' after struct  <err_expected_after:Error>
      fix-it:{6:20-6:20}:";"
```
-pedantic: same.
AST:
```
TypedefDecl col:13 referenced T 'int'
VarDecl col:5 T2 'int' cinit
VarDecl col:10 invalid T 'unsigned int'
VarDecl col:3 invalid T 'T':'int'
VarDecl col:7 c 'T':'int'
RecordDecl col:8 struct S definition
  FieldDecl col:16 m 'int'
VarDecl col:25 d 'int'
```

#### 1.11 missing type specifier at file scope: x; const x; f(); static y;
```c
x;
const x2;
f();
static y;
register;
```
```
t.c:1:1: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]  <ext_missing_type_specifier:ExtWarn>
      fix-it:{1:1-1:1}:"int"
t.c:2:7: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]  <ext_missing_type_specifier:ExtWarn>
      fix-it:{2:1-2:1}:"int"
t.c:3:1: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]  <ext_missing_type_specifier:ExtWarn>
      fix-it:{3:1-3:1}:"int"
t.c:4:8: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]  <ext_missing_type_specifier:ExtWarn>
      fix-it:{4:1-4:1}:"int"
t.c:5:1: warning: declaration does not declare anything [-Wmissing-declarations]  <ext_no_declarators:ExtWarn>
```
-pedantic adds:
```
t.c:3:2: warning: a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]  <warn_strict_prototypes:Extension>
      fix-it:{3:3-3:3}:"void"
```
-pedantic-errors makes errors of: `3:2 a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]`; `5:1 declaration does not declare anything [-Wmissing-declarations]`
AST:
```
VarDecl col:1 x 'int'
VarDecl col:7 x2 'const int'
FunctionDecl col:1 f 'int ()'
VarDecl col:8 y 'int' static
```

#### 1.12 missing type specifier with initializer, in parameter, in struct member
```c
x = 1;
void g(const p);
struct S { const m; };
```
```
t.c:1:1: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]  <ext_missing_type_specifier:ExtWarn>
      fix-it:{1:1-1:1}:"int"
t.c:2:14: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]  <ext_missing_type_specifier:ExtWarn>
      fix-it:{2:8-2:8}:"int"
t.c:3:18: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]  <ext_missing_type_specifier:ExtWarn>
      fix-it:{3:12-3:12}:"int"
```
-pedantic: same.
AST:
```
VarDecl col:1 x 'int' cinit
FunctionDecl col:6 g 'void (const int)'
  ParmVarDecl col:14 p 'const int'
RecordDecl col:8 struct S definition
  FieldDecl col:18 m 'const int'
```

#### 1.13 implicit int: -std=c89 and -Wno-implicit-int
```c
x;
const y;
f(void) { return 0; }
```
```
t.c:1:1: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]  <ext_missing_type_specifier:ExtWarn>
      fix-it:{1:1-1:1}:"int"
t.c:2:7: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]  <ext_missing_type_specifier:ExtWarn>
      fix-it:{2:1-2:1}:"int"
t.c:3:1: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]  <ext_missing_type_specifier:ExtWarn>
      fix-it:{3:1-3:1}:"int"
```
-pedantic: same.
`-std=c89`:
```
(no diagnostics)
```
`-std=c89 -pedantic`:
```
(no diagnostics)
```
`-Wno-implicit-int`:
```
(no diagnostics)
```
`-Werror=implicit-int`:
```
t.c:1:1: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]  <ext_missing_type_specifier:ExtWarn>
      fix-it:{1:1-1:1}:"int"
t.c:2:7: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]  <ext_missing_type_specifier:ExtWarn>
      fix-it:{2:1-2:1}:"int"
t.c:3:1: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]  <ext_missing_type_specifier:ExtWarn>
      fix-it:{3:1-3:1}:"int"
```
AST:
```
VarDecl col:1 x 'int'
VarDecl col:7 y 'const int'
FunctionDecl col:1 f 'int (void)'
```

#### 1.14 unknown type name (identifier where type expected)
```c
foo x;
foo *p;
void g(foo a, bar b);
```
```
t.c:1:1: error: unknown type name 'foo'  <err_unknown_typename:Error>
t.c:2:1: error: unknown type name 'foo'  <err_unknown_typename:Error>
t.c:3:8: error: unknown type name 'foo'  <err_unknown_typename:Error>
t.c:3:15: error: unknown type name 'bar'  <err_unknown_typename:Error>
```
-pedantic: same.
AST:
```
VarDecl col:5 invalid x 'int'
VarDecl col:6 invalid p 'int *'
FunctionDecl col:6 invalid g 'void (int, int)'
  ParmVarDecl col:12 invalid a 'int'
  ParmVarDecl col:19 invalid b 'int'
```

#### 1.15 duplicate qualifiers (C11 allows); through typedef
```c
typedef const int CI;
const const int a;
volatile volatile int b;
const CI c;
int * restrict restrict p;
```
```
t.c:2:7: warning: duplicate 'const' declaration specifier [-Wduplicate-decl-specifier]  <warn_duplicate_declspec:Warning>
t.c:3:10: warning: duplicate 'volatile' declaration specifier [-Wduplicate-decl-specifier]  <warn_duplicate_declspec:Warning>
t.c:5:16: warning: duplicate 'restrict' declaration specifier [-Wduplicate-decl-specifier]  <warn_duplicate_declspec:Warning>
```
-pedantic: same.
`-std=c99 -pedantic`:
```
t.c:2:7: warning: duplicate 'const' declaration specifier [-Wduplicate-decl-specifier]  <warn_duplicate_declspec:Warning>
t.c:3:10: warning: duplicate 'volatile' declaration specifier [-Wduplicate-decl-specifier]  <warn_duplicate_declspec:Warning>
t.c:5:16: warning: duplicate 'restrict' declaration specifier [-Wduplicate-decl-specifier]  <warn_duplicate_declspec:Warning>
```
`-std=c89 -pedantic`:
```
t.c:2:7: warning: duplicate 'const' declaration specifier [-Wduplicate-decl-specifier]  <warn_duplicate_declspec:Warning>
      fix-it:{2:7-2:13}:""
t.c:3:10: warning: duplicate 'volatile' declaration specifier [-Wduplicate-decl-specifier]  <warn_duplicate_declspec:Warning>
      fix-it:{3:10-3:19}:""
t.c:4:1: warning: duplicate 'const' declaration specifier [-Wduplicate-decl-specifier]  <warn_duplicate_declspec:Warning>
t.c:5:15: error: expected ';' after top level declarator  <err_invalid_token_after_toplevel_declarator:Error>
      fix-it:{5:15-5:15}:";"
```
AST:
```
TypedefDecl col:19 referenced CI 'const int'
VarDecl col:17 a 'const int'
VarDecl col:23 b 'volatile int'
VarDecl col:10 c 'const CI':'const int'
VarDecl col:25 p 'int *restrict'
```

#### 1.16 multiple storage classes
```c
static extern int a;
extern static int b;
static static int c;
typedef static int T;
static typedef int T2;
register auto int d;
```
```
t.c:1:8: error: cannot combine with previous 'static' declaration specifier  <err_invalid_decl_spec_combination:Error>
t.c:2:8: error: cannot combine with previous 'extern' declaration specifier  <err_invalid_decl_spec_combination:Error>
t.c:3:8: warning: duplicate 'static' declaration specifier [-Wduplicate-decl-specifier]  <ext_warn_duplicate_declspec:ExtWarn>
      fix-it:{3:8-3:15}:""
t.c:4:9: error: cannot combine with previous 'typedef' declaration specifier  <err_invalid_decl_spec_combination:Error>
t.c:5:8: error: cannot combine with previous 'static' declaration specifier  <err_invalid_decl_spec_combination:Error>
t.c:6:10: error: cannot combine with previous 'register' declaration specifier  <err_invalid_decl_spec_combination:Error>
t.c:6:19: error: illegal storage class on file-scoped variable  <err_typecheck_sclass_fscope:Error>
```
-pedantic: same.
-pedantic-errors makes errors of: `3:8 duplicate 'static' declaration specifier [-Wduplicate-decl-specifier]`
AST:
```
VarDecl col:19 a 'int' static
VarDecl col:19 b 'int' extern
VarDecl col:19 c 'int' static
TypedefDecl col:20 T 'int'
VarDecl col:20 T2 'int' static
VarDecl col:19 invalid d 'int' register
```

#### 1.17 auto / register at file scope
```c
auto int a;
register int b;
register int g(void);
```
```
t.c:1:10: error: illegal storage class on file-scoped variable  <err_typecheck_sclass_fscope:Error>
t.c:2:14: error: illegal storage class on file-scoped variable  <err_typecheck_sclass_fscope:Error>
t.c:3:1: error: illegal storage class on function  <err_typecheck_sclass_func:Error>
```
-pedantic: same.
AST:
```
VarDecl col:10 invalid a 'int' auto
VarDecl col:14 invalid b 'int' register
FunctionDecl col:14 invalid g 'int (void)'
```

#### 1.18 typedef with storage class / with inline / with _Noreturn / _Thread_local
```c
typedef extern int T1;
typedef _Thread_local int T2;
typedef inline int T3;
typedef _Noreturn int T4;
typedef int F(void);
inline F f;
```
```
t.c:1:9: error: cannot combine with previous 'typedef' declaration specifier  <err_invalid_decl_spec_combination:Error>
t.c:2:9: error: cannot combine with previous 'typedef' declaration specifier  <err_invalid_decl_spec_combination:Error>
t.c:3:9: error: 'inline' can only appear on functions  <err_inline_non_function:Error>
t.c:4:9: error: '_Noreturn' can only appear on functions  <err_noreturn_non_function:Error>
```
-pedantic: same.
AST:
```
TypedefDecl col:20 T1 'int'
TypedefDecl col:27 T2 'int'
TypedefDecl col:20 T3 'int'
TypedefDecl col:23 T4 'int'
TypedefDecl col:13 referenced F 'int (void)'
FunctionDecl col:10 f 'F':'int (void)' inline
```

#### 1.19 inline / _Noreturn on non-functions
```c
inline int a;
_Noreturn int b;
struct S { inline int m; };
void g(inline int p);
```
```
t.c:1:1: error: 'inline' can only appear on functions  <err_inline_non_function:Error>
t.c:2:1: error: '_Noreturn' can only appear on functions  <err_noreturn_non_function:Error>
t.c:3:12: error: type name does not allow function specifier to be specified  <err_typename_invalid_functionspec:Error>
t.c:4:8: error: 'inline' can only appear on functions  <err_inline_non_function:Error>
```
-pedantic: same.
AST:
```
VarDecl col:12 a 'int'
VarDecl col:15 b 'int'
RecordDecl col:8 struct S definition
  FieldDecl col:23 m 'int'
FunctionDecl col:6 g 'void (int)'
  ParmVarDecl col:19 p 'int'
```

#### 1.20 duplicate inline / _Noreturn
```c
inline inline void f(void);
_Noreturn _Noreturn void g(void);
```
```
t.c:1:8: warning: duplicate 'inline' declaration specifier [-Wduplicate-decl-specifier]  <warn_duplicate_declspec:Warning>
t.c:2:11: warning: duplicate '_Noreturn' declaration specifier [-Wduplicate-decl-specifier]  <warn_duplicate_declspec:Warning>
```
-pedantic: same.
`-std=c99 -pedantic`:
```
t.c:1:8: warning: duplicate 'inline' declaration specifier [-Wduplicate-decl-specifier]  <warn_duplicate_declspec:Warning>
t.c:2:1: warning: '_Noreturn' is a C11 extension [-Wc11-extensions]  <ext_c11_feature:Extension>
t.c:2:11: warning: '_Noreturn' is a C11 extension [-Wc11-extensions]  <ext_c11_feature:Extension>
t.c:2:11: warning: duplicate '_Noreturn' declaration specifier [-Wduplicate-decl-specifier]  <warn_duplicate_declspec:Warning>
```
AST:
```
FunctionDecl col:20 f 'void (void)' inline
FunctionDecl col:26 g 'void (void)'
  C11NoReturnAttr
```

#### 1.21 inline main, _Noreturn main
```c
inline int main(void) { return 0; }
```
```
t.c:1:1: error: 'main' is not allowed to be declared inline  <err_inline_main:Error>
      fix-it:{1:1-1:8}:""
```
-pedantic: same.
AST:
```
FunctionDecl col:12 main 'int (void)' inline
```

#### 1.22 _Thread_local combinations
```c
_Thread_local int a;
static _Thread_local int b;
extern _Thread_local int c;
_Thread_local static int d;
register _Thread_local int e;
auto _Thread_local int f;
_Thread_local void g(void);
void h(void) { _Thread_local int l; }
void h2(_Thread_local int p);
_Thread_local _Thread_local int i;
```
```
t.c:5:10: error: cannot combine with previous 'register' declaration specifier  <err_invalid_decl_spec_combination:Error>
t.c:5:28: error: illegal storage class on file-scoped variable  <err_typecheck_sclass_fscope:Error>
t.c:6:6: error: cannot combine with previous 'auto' declaration specifier  <err_invalid_decl_spec_combination:Error>
t.c:6:24: error: illegal storage class on file-scoped variable  <err_typecheck_sclass_fscope:Error>
t.c:7:1: error: '_Thread_local' is only allowed on variable declarations  <err_invalid_thread:Error>
t.c:8:16: error: '_Thread_local' variables must have global storage  <err_thread_non_global:Error>
t.c:9:9: error: '_Thread_local' is only allowed on variable declarations  <err_invalid_thread:Error>
t.c:10:15: warning: duplicate '_Thread_local' declaration specifier [-Wduplicate-decl-specifier]  <ext_warn_duplicate_declspec:ExtWarn>
      fix-it:{10:15-10:29}:""
```
-pedantic: same.
-pedantic-errors makes errors of: `10:15 duplicate '_Thread_local' declaration specifier [-Wduplicate-decl-specifier]`
AST:
```
VarDecl col:19 a 'int' tls
VarDecl col:26 b 'int' static tls
VarDecl col:26 c 'int' extern tls
VarDecl col:26 d 'int' static tls
VarDecl col:28 invalid e 'int' register
VarDecl col:24 invalid f 'int' auto
FunctionDecl col:20 g 'void (void)'
FunctionDecl col:6 h 'void (void)'
FunctionDecl col:6 h2 'void (int)'
  ParmVarDecl col:27 p 'int'
VarDecl col:33 i 'int' tls
```

#### 1.23 _Thread_local in C99 / pedantic
```c
_Thread_local int a;
```
flags: `-std=c99`
```
(no diagnostics)
```
-pedantic adds:
```
t.c:1:1: warning: '_Thread_local' is a C11 extension [-Wc11-extensions]  <ext_c11_feature:Extension>
```
-pedantic-errors makes errors of: `1:1 '_Thread_local' is a C11 extension [-Wc11-extensions]`
AST:
```
VarDecl col:19 a 'int' tls
```

#### 1.24 _Alignas on a typedef, bit-field, function, parameter, register
```c
typedef _Alignas(8) int T;
struct S { _Alignas(8) int bf : 3; };
_Alignas(8) void f(void);
void g(_Alignas(8) int p);
void h(void) { register _Alignas(8) int r; }
```
```
t.c:1:9: error: '_Alignas' attribute only applies to variables and fields  <warn_attribute_wrong_decl_type:Warning>
t.c:2:12: error: '_Alignas' attribute cannot be applied to a bit-field  <err_alignas_attribute_wrong_decl_type:Error>
t.c:3:1: error: '_Alignas' attribute only applies to variables and fields  <warn_attribute_wrong_decl_type:Warning>
t.c:4:8: error: '_Alignas' attribute cannot be applied to a function parameter  <err_alignas_attribute_wrong_decl_type:Error>
t.c:5:25: error: '_Alignas' attribute cannot be applied to a variable with 'register' storage class  <err_alignas_attribute_wrong_decl_type:Error>
```
-pedantic: same.
AST:
```
TypedefDecl col:25 T 'int'
RecordDecl col:8 struct S definition
  FieldDecl col:28 bf 'int'
FunctionDecl col:18 f 'void (void)'
FunctionDecl col:6 g 'void (int)'
  ParmVarDecl col:24 p 'int'
FunctionDecl col:6 h 'void (void)'
```

#### 1.25 _Alignas weaker than natural, not power of two, zero, non-constant, type form
```c
_Alignas(1) int a;
_Alignas(3) int b;
_Alignas(0) int c;
int n;
_Alignas(n) int d;
_Alignas(double) char e;
_Alignas(void) int f;
_Alignas(1ULL<<40) int g;
```
```
t.c:1:1: error: requested alignment is less than minimum alignment of 4 for type 'int'  <err_alignas_underaligned:Error>
t.c:2:1: error: requested alignment is not a power of 2  <err_alignment_not_power_of_two:Error>
t.c:5:10: error: 'aligned' attribute requires integer constant  <err_aligned_attribute_argument_not_int:Error>
t.c:7:1: error: requested alignment is less than minimum alignment of 4 for type 'int'  <err_alignas_underaligned:Error>
t.c:8:1: error: requested alignment must be 4294967296 bytes or smaller  <err_attribute_aligned_too_great:Error>
```
-pedantic adds:
```
t.c:7:10: warning: invalid application of 'alignof' to a void type [-Wpointer-arith]  <ext_sizeof_alignof_void_type:Extension>
```
-pedantic-errors makes errors of: `7:10 invalid application of 'alignof' to a void type [-Wpointer-arith]`
AST:
```
VarDecl col:17 a 'int'
  AlignedAttr _Alignas
VarDecl col:17 b 'int'
VarDecl col:17 c 'int'
  AlignedAttr _Alignas
VarDecl col:5 used n 'int'
VarDecl col:17 d 'int'
VarDecl col:23 e 'char'
  AlignedAttr _Alignas 'double'
VarDecl col:20 f 'int'
  AlignedAttr _Alignas 'void'
VarDecl col:24 g 'int'
```

#### 1.26 _Alignas: conflicting alignment on redeclaration
```c
_Alignas(16) extern int a;
_Alignas(8) extern int a;
extern int b;
_Alignas(16) int b;
```
```
t.c:2:1: error: redeclaration has different alignment requirement (8 vs 16)  <err_alignas_mismatch:Error>
t.c:1:1: note: previous declaration is here  <note_previous_declaration:Note>
```
-pedantic: same.
AST:
```
VarDecl col:25 a 'int' extern
  AlignedAttr _Alignas
VarDecl prev col:24 a 'int' extern
  AlignedAttr Inherited _Alignas
  AlignedAttr _Alignas
VarDecl col:12 b 'int' extern
VarDecl prev col:18 b 'int'
  AlignedAttr _Alignas
```

#### 1.27 restrict on a non-pointer, on a pointer to function, through typedef
```c
restrict int a;
int restrict b;
typedef int *IP;
restrict IP c;
void (* restrict fp)(void);
typedef void F(void);
F * restrict fp2;
int (* restrict ap)[3];
```
```
t.c:1:1: error: restrict requires a pointer or reference ('int' is invalid)  <err_typecheck_invalid_restrict_not_pointer:Error>
t.c:2:5: error: restrict requires a pointer or reference ('int' is invalid)  <err_typecheck_invalid_restrict_not_pointer:Error>
t.c:5:7: error: pointer to function type 'void (void)' may not be 'restrict' qualified  <err_typecheck_invalid_restrict_invalid_pointee:Error>
t.c:7:3: error: pointer to function type 'F' (aka 'void (void)') may not be 'restrict' qualified  <err_typecheck_invalid_restrict_invalid_pointee:Error>
```
-pedantic: same.
AST:
```
VarDecl col:14 a 'int'
VarDecl col:14 b 'int'
TypedefDecl col:14 referenced IP 'int *'
VarDecl col:13 c 'restrict IP':'int *restrict'
VarDecl col:18 fp 'void (*)(void)'
TypedefDecl col:14 referenced F 'void (void)'
VarDecl col:14 fp2 'F *'
VarDecl col:17 ap 'int (*restrict)[3]'
```

#### 1.28 qualifiers on a function type through a typedef
```c
typedef void F(void);
const F f1;
volatile F f2;
F const *p;
```
```
t.c:2:1: warning: 'const' qualifier on function type 'F' (aka 'void (void)') has unspecified behavior  <warn_typecheck_function_qualifiers_unspecified:Warning>
      fix-it:{2:1-2:7}:""
t.c:3:1: warning: 'volatile' qualifier on function type 'F' (aka 'void (void)') has unspecified behavior  <warn_typecheck_function_qualifiers_unspecified:Warning>
      fix-it:{3:1-3:10}:""
t.c:4:3: warning: 'const' qualifier on function type 'F' (aka 'void (void)') has unspecified behavior  <warn_typecheck_function_qualifiers_unspecified:Warning>
      fix-it:{4:3-4:9}:""
```
-pedantic: same.
`-std=c11 -Wall`:
```
t.c:2:1: warning: 'const' qualifier on function type 'F' (aka 'void (void)') has unspecified behavior  <warn_typecheck_function_qualifiers_unspecified:Warning>
      fix-it:{2:1-2:7}:""
t.c:3:1: warning: 'volatile' qualifier on function type 'F' (aka 'void (void)') has unspecified behavior  <warn_typecheck_function_qualifiers_unspecified:Warning>
      fix-it:{3:1-3:10}:""
t.c:4:3: warning: 'const' qualifier on function type 'F' (aka 'void (void)') has unspecified behavior  <warn_typecheck_function_qualifiers_unspecified:Warning>
      fix-it:{4:3-4:9}:""
```
AST:
```
TypedefDecl col:14 referenced F 'void (void)'
FunctionDecl col:9 f1 'F':'void (void)'
FunctionDecl col:12 f2 'F':'void (void)'
VarDecl col:10 p 'F *'
```

#### 1.29 C99 type specifiers in C89 (long long, _Bool)
```c
long long a;
_Bool b;
```
flags: `-std=c89`
```
(no diagnostics)
```
-pedantic adds:
```
t.c:1:1: warning: 'long long' is an extension when C99 mode is not enabled [-Wlong-long]  <ext_c99_longlong:Extension>
t.c:2:1: warning: '_Bool' is a C99 extension [-Wc99-extensions]  <ext_c99_feature:Extension>
```
-pedantic-errors makes errors of: `1:1 'long long' is an extension when C99 mode is not enabled [-Wlong-long]`; `2:1 '_Bool' is a C99 extension [-Wc99-extensions]`
`-pedantic`:
```
t.c:1:1: warning: 'long long' is an extension when C99 mode is not enabled [-Wlong-long]  <ext_c99_longlong:Extension>
t.c:2:1: warning: '_Bool' is a C99 extension [-Wc99-extensions]  <ext_c99_feature:Extension>
```
AST:
```
VarDecl col:11 a 'long long'
VarDecl col:7 b '_Bool'
```

## 2. Declarators

#### 2.01 function returning a function / an array; array of functions
```c
int f(void)(void);
int g(void)[3];
int a[3](void);
typedef int F(void);
F h(void);
typedef int A[3];
A k(void);
F arr[2];
```
```
t.c:1:6: error: function cannot return function type 'int (void)'  <err_func_returning_array_function:Error>
t.c:2:6: error: function cannot return array type 'int[3]'  <err_func_returning_array_function:Error>
t.c:3:6: error: 'a' declared as array of functions of type 'int (void)'  <err_illegal_decl_array_of_functions:Error>
t.c:5:4: error: function cannot return function type 'F' (aka 'int (void)')  <err_func_returning_array_function:Error>
t.c:7:4: error: function cannot return array type 'A' (aka 'int[3]')  <err_func_returning_array_function:Error>
t.c:8:6: error: 'arr' declared as array of functions of type 'F' (aka 'int (void)')  <err_illegal_decl_array_of_functions:Error>
```
-pedantic: same.
AST:
```
FunctionDecl col:5 invalid f 'int (void)'
FunctionDecl col:5 invalid g 'int (void)'
VarDecl col:5 invalid a 'int'
TypedefDecl col:13 referenced F 'int (void)'
FunctionDecl col:3 invalid h 'int (void)'
TypedefDecl col:13 referenced A 'int[3]'
FunctionDecl col:3 invalid k 'int (void)'
VarDecl col:3 invalid arr 'int'
```

#### 2.02 array of void, of incomplete struct, of incomplete array; pointer to them ok
```c
void a[3];
struct S b[3];
int c[][3];
int d[3][];
extern struct S e[];
struct S (*p)[3];
```
```
t.c:1:7: error: array has incomplete element type 'void'  <err_array_incomplete_or_sizeless_type:Error>
t.c:2:11: error: array has incomplete element type 'struct S'  <err_array_incomplete_or_sizeless_type:Error>
t.c:2:8: note: forward declaration of 'struct S'  <note_forward_declaration:Note>
t.c:4:6: error: array has incomplete element type 'int[]'  <err_array_incomplete_or_sizeless_type:Error>
t.c:5:18: error: array has incomplete element type 'struct S'  <err_array_incomplete_or_sizeless_type:Error>
t.c:2:8: note: forward declaration of 'struct S'  <note_forward_declaration:Note>
t.c:6:14: error: array has incomplete element type 'struct S'  <err_array_incomplete_or_sizeless_type:Error>
t.c:2:8: note: forward declaration of 'struct S'  <note_forward_declaration:Note>
t.c:3:5: warning: tentative array definition assumed to have one element  <warn_tentative_incomplete_array:Warning>
```
-pedantic: same.
AST:
```
VarDecl col:6 invalid a 'int'
RecordDecl col:8 struct S
VarDecl col:10 invalid b 'int'
VarDecl col:5 c 'int[1][3]'
VarDecl col:5 invalid d 'int'
VarDecl col:17 invalid e 'int' extern
```

#### 2.03 negative / zero / non-integer / non-constant array sizes at file scope
```c
int a[-1];
int b[0];
int c[1.5];
int n;
int d[n];
int e[(int)2.0];
char *p;
int f[p];
```
```
t.c:1:7: error: 'a' declared as an array with a negative size  <err_decl_negative_array_size:Error>
t.c:3:7: error: size of array has non-integer type 'double'  <err_array_size_non_int:Error>
t.c:5:5: error: variable length array declaration not allowed at file scope  <err_vla_decl_in_file_scope:Error>
t.c:8:7: error: size of array has non-integer type 'char *'  <err_array_size_non_int:Error>
```
-pedantic adds:
```
t.c:2:7: warning: zero size arrays are an extension [-Wzero-length-array]  <ext_typecheck_zero_array_size:Extension>
```
-pedantic-errors makes errors of: `2:7 zero size arrays are an extension [-Wzero-length-array]`
AST:
```
VarDecl col:5 invalid a 'int'
VarDecl col:5 b 'int[0]'
VarDecl col:5 invalid c 'int'
VarDecl col:5 used n 'int'
VarDecl col:5 invalid d 'int[n]'
VarDecl col:5 e 'int[2]'
VarDecl col:7 used p 'char *'
VarDecl col:5 invalid f 'int'
```

#### 2.04 zero-size array (pedantic) and zero-size array in a struct
```c
struct S { int n; int z[0]; };
int g[0];
```
```
(no diagnostics)
```
-pedantic adds:
```
t.c:1:25: warning: zero size arrays are an extension [-Wzero-length-array]  <ext_typecheck_zero_array_size:Extension>
t.c:2:7: warning: zero size arrays are an extension [-Wzero-length-array]  <ext_typecheck_zero_array_size:Extension>
```
-pedantic-errors makes errors of: `1:25 zero size arrays are an extension [-Wzero-length-array]`; `2:7 zero size arrays are an extension [-Wzero-length-array]`
AST:
```
RecordDecl col:8 struct S definition
  FieldDecl col:16 n 'int'
  FieldDecl col:23 z 'int[0]'
VarDecl col:5 g 'int[0]'
```

#### 2.05 [*] outside a prototype; [*] in a definition's parameter
```c
int a[*];
void f(int p[*]);
void g(int p[*]) {}
void h(int (*p)[*]);
```
```
t.c:1:6: error: star modifier used outside of function prototype  <err_array_star_outside_prototype:Error>
t.c:3:12: error: variable length array must be bound in function definition  <err_array_star_in_function_definition:Error>
```
-pedantic: same.
AST:
```
VarDecl col:5 invalid a 'int[]'
FunctionDecl col:6 f 'void (int *)'
  ParmVarDecl col:12 p 'int *'
FunctionDecl col:6 g 'void (int *)'
  ParmVarDecl col:12 p 'int *'
FunctionDecl col:6 h 'void (int (*)[*])'
  ParmVarDecl col:14 p 'int (*)[*]'
```

#### 2.06 static / qualifiers in array declarators outside the outermost parameter level
```c
int a[static 3];
int b[const 3];
void f(int p[static 3]);
void g(int p[3][static 3]);
void h(int (*p)[const 3]);
void k(int p[const static 3]);
void m(int p[static]);
struct S { int m[static 2]; };
```
```
t.c:1:6: error: 'static' used in array declarator outside of function prototype  <err_array_static_outside_prototype:Error>
t.c:2:6: error: type qualifier used in array declarator outside of function prototype  <err_array_static_outside_prototype:Error>
t.c:4:16: error: 'static' used in non-outermost array type derivation  <err_array_static_not_outermost:Error>
t.c:5:16: error: type qualifier used in non-outermost array type derivation  <err_array_static_not_outermost:Error>
t.c:7:14: error: 'static' may not be used without an array size  <err_unspecified_size_with_static:Error>
t.c:8:17: error: 'static' used in array declarator outside of function prototype  <err_array_static_outside_prototype:Error>
```
-pedantic: same.
AST:
```
VarDecl col:5 invalid a 'int[3]'
VarDecl col:5 invalid b 'int[3]'
FunctionDecl col:6 f 'void (int *)'
  ParmVarDecl col:12 p 'int *'
FunctionDecl col:6 invalid g 'void (int (*)[3])'
  ParmVarDecl col:12 invalid p 'int (*)[3]'
FunctionDecl col:6 invalid h 'void (int (*)[3])'
  ParmVarDecl col:14 invalid p 'int (*)[3]'
FunctionDecl col:6 k 'void (int *const)'
  ParmVarDecl col:12 p 'int *const'
FunctionDecl col:6 m 'void (int *)'
  ParmVarDecl col:12 p 'int *'
RecordDecl col:8 invalid struct S definition
  FieldDecl col:16 invalid m 'int[2]'
```

#### 2.07 C99 array features in C89
```c
void f(int p[static 3]);
void g(int p[const]);
void h(int n, int p[n]);
```
flags: `-std=c89 -pedantic`
```
t.c:1:13: warning: static array size is a C99 feature [-Wc99-extensions]  <ext_c99_array_usage:Extension>
t.c:2:13: warning: qualifier in array size is a C99 feature [-Wc99-extensions]  <ext_c99_array_usage:Extension>
t.c:3:21: warning: variable length arrays are a C99 feature [-Wvla-extension]  <ext_vla:Extension>
```
-pedantic: same.
-pedantic-errors makes errors of: `1:13 static array size is a C99 feature [-Wc99-extensions]`; `2:13 qualifier in array size is a C99 feature [-Wc99-extensions]`; `3:21 variable length arrays are a C99 feature [-Wvla-extension]`
AST:
```
FunctionDecl col:6 f 'void (int *)'
  ParmVarDecl col:12 p 'int *'
FunctionDecl col:6 g 'void (int *const)'
  ParmVarDecl col:12 p 'int *const'
FunctionDecl col:6 h 'void (int, int *)'
  ParmVarDecl col:12 used n 'int'
  ParmVarDecl col:19 p 'int *'
```

#### 2.08 too-large arrays
```c
char a[1ULL << 61];
char b[1ULL << 62];
char c[0x7fffffffffffffff];
int d[1ULL << 61];
struct S { char x[1ULL<<62]; char y[1ULL<<62]; } s;
char e[-1ULL];
```
```
t.c:1:8: error: array is too large (2305843009213693952 elements)  <err_array_too_large:Error>
t.c:2:8: error: array is too large (4611686018427387904 elements)  <err_array_too_large:Error>
t.c:3:8: error: array is too large (9223372036854775807 elements)  <err_array_too_large:Error>
t.c:4:7: error: array is too large (2305843009213693952 elements)  <err_array_too_large:Error>
t.c:5:19: error: array is too large (4611686018427387904 elements)  <err_array_too_large:Error>
t.c:5:37: error: array is too large (4611686018427387904 elements)  <err_array_too_large:Error>
t.c:6:8: error: array is too large (18446744073709551615 elements)  <err_array_too_large:Error>
```
-pedantic: same.
AST:
```
VarDecl col:6 invalid a 'int'
VarDecl col:6 invalid b 'int'
VarDecl col:6 invalid c 'int'
VarDecl col:5 invalid d 'int'
RecordDecl col:8 invalid struct S definition
  FieldDecl col:17 invalid x 'int'
  FieldDecl col:35 invalid y 'int'
VarDecl col:50 s 'struct S'
VarDecl col:6 invalid e 'int'
```

#### 2.09 too-large arrays on a 32-bit target
```c
char a[0x7fffffff];
char b[0x80000000];
int c[0x40000000];
```
flags: `--target=i386-linux-gnu`
```
t.c:3:7: error: array is too large (1073741824 elements)  <err_array_too_large:Error>
```
-pedantic: same.
AST:
```
VarDecl col:6 a 'char[2147483647]'
VarDecl col:6 b 'char[2147483648]'
VarDecl col:5 invalid c 'int'
```

#### 2.10 parameter named twice; parameter named like the function
```c
void f(int a, int a);
void g(int a, int a) {}
void h(int h);
```
```
t.c:1:19: error: redefinition of parameter 'a'  <err_param_redefinition:Error>
t.c:1:12: note: previous declaration is here  <note_previous_declaration:Note>
t.c:2:19: error: redefinition of parameter 'a'  <err_param_redefinition:Error>
t.c:2:12: note: previous declaration is here  <note_previous_declaration:Note>
t.c:2:19: warning: omitting the parameter name in a function definition is a C23 extension [-Wc23-extensions]  <ext_parameter_name_omitted_c23:ExtWarn>
```
-pedantic: same.
-pedantic-errors makes errors of: `2:19 omitting the parameter name in a function definition is a C23 extension [-Wc23-extensions]`
AST:
```
FunctionDecl col:6 invalid f 'void (int, int)'
  ParmVarDecl col:12 a 'int'
  ParmVarDecl col:19 invalid 'int'
FunctionDecl col:6 invalid g 'void (int, int)'
  ParmVarDecl col:12 a 'int'
  ParmVarDecl col:19 invalid 'int'
FunctionDecl col:6 h 'void (int)'
  ParmVarDecl col:12 h 'int'
```

#### 2.11 void as a parameter with a name, with others, qualified, typedef'd void
```c
void f(void x);
void g(int, void);
void h(void, int);
void k(const void);
typedef void V;
void m(V);
void n(void, ...);
void o(void) {}
void p(void x) {}
```
```
t.c:1:13: error: argument may not have 'void' type  <err_param_with_void_type:Error>
t.c:2:17: error: 'void' must be the first and only parameter if specified  <err_void_only_param:Error>
t.c:3:12: error: 'void' must be the first and only parameter if specified  <err_void_only_param:Error>
t.c:4:7: error: 'void' as parameter must not have type qualifiers  <err_void_param_qualified:Error>
t.c:7:12: error: 'void' must be the first and only parameter if specified  <err_void_only_param:Error>
t.c:9:13: error: argument may not have 'void' type  <err_param_with_void_type:Error>
```
-pedantic: same.
AST:
```
FunctionDecl col:6 f 'void (int)'
  ParmVarDecl col:13 x 'int'
FunctionDecl col:6 g 'void (int, int)'
  ParmVarDecl col:11 'int'
  ParmVarDecl col:17 'int'
FunctionDecl col:6 h 'void (int, int)'
  ParmVarDecl col:12 'int'
  ParmVarDecl col:17 'int'
FunctionDecl col:6 k 'void (void)'
TypedefDecl col:14 referenced V 'void'
FunctionDecl col:6 m 'void (void)'
FunctionDecl col:6 n 'void (int, ...)'
  ParmVarDecl col:12 'int'
FunctionDecl col:6 o 'void (void)'
FunctionDecl col:6 p 'void (int)'
  ParmVarDecl col:13 x 'int'
```

#### 2.12 unnamed parameter in a definition (C11 error? C2x)
```c
int f(int) { return 0; }
int g(int, float b) { return b; }
```
```
t.c:1:10: warning: omitting the parameter name in a function definition is a C23 extension [-Wc23-extensions]  <ext_parameter_name_omitted_c23:ExtWarn>
t.c:2:10: warning: omitting the parameter name in a function definition is a C23 extension [-Wc23-extensions]  <ext_parameter_name_omitted_c23:ExtWarn>
```
-pedantic: same.
-pedantic-errors makes errors of: `1:10 omitting the parameter name in a function definition is a C23 extension [-Wc23-extensions]`; `2:10 omitting the parameter name in a function definition is a C23 extension [-Wc23-extensions]`
`-std=c2x`:
```
(no diagnostics)
```
`-std=c2x -pedantic`:
```
(no diagnostics)
```
AST:
```
FunctionDecl col:5 f 'int (int)'
  ParmVarDecl col:10 'int'
FunctionDecl col:5 g 'int (int, float)'
  ParmVarDecl col:10 'int'
  ParmVarDecl col:18 used b 'float'
```

#### 2.13 parameter of incomplete type: declaration vs definition
```c
struct S;
void f(struct S s);
void g(struct S s) {}
void h(struct S);
struct S k(void);
struct S m(void) { }
void n(void v);
```
```
t.c:3:17: error: variable has incomplete type 'struct S'  <err_typecheck_decl_incomplete_type:Error>
t.c:1:8: note: forward declaration of 'struct S'  <note_forward_declaration:Note>
t.c:6:10: error: incomplete result type 'struct S' in function definition  <err_func_def_incomplete_result:Error>
t.c:1:8: note: forward declaration of 'struct S'  <note_forward_declaration:Note>
t.c:7:13: error: argument may not have 'void' type  <err_param_with_void_type:Error>
```
-pedantic: same.
AST:
```
RecordDecl col:8 struct S
FunctionDecl col:6 f 'void (struct S)'
  ParmVarDecl col:17 s 'struct S'
FunctionDecl col:6 g 'void (struct S)'
  ParmVarDecl col:17 invalid s 'struct S'
FunctionDecl col:6 h 'void (struct S)'
  ParmVarDecl col:16 'struct S'
FunctionDecl col:10 k 'struct S (void)'
FunctionDecl col:10 invalid m 'struct S (void)'
FunctionDecl col:6 n 'void (int)'
  ParmVarDecl col:13 v 'int'
```

#### 2.14 parameter of incomplete array type; array parameter of incomplete element
```c
struct S;
void f(int p[]);
void g(struct S p[]);
void h(struct S p[]) {}
void k(int p[][]);
```
```
t.c:3:18: error: array has incomplete element type 'struct S'  <err_array_incomplete_or_sizeless_type:Error>
t.c:1:8: note: forward declaration of 'struct S'  <note_forward_declaration:Note>
t.c:4:18: error: array has incomplete element type 'struct S'  <err_array_incomplete_or_sizeless_type:Error>
t.c:1:8: note: forward declaration of 'struct S'  <note_forward_declaration:Note>
t.c:5:13: error: array has incomplete element type 'int[]'  <err_array_incomplete_or_sizeless_type:Error>
```
-pedantic: same.
AST:
```
RecordDecl col:8 struct S
FunctionDecl col:6 f 'void (int *)'
  ParmVarDecl col:12 p 'int *'
FunctionDecl col:6 invalid g 'void (int)'
  ParmVarDecl col:17 invalid p 'int'
FunctionDecl col:6 invalid h 'void (int)'
  ParmVarDecl col:17 invalid p 'int'
FunctionDecl col:6 invalid k 'void (int)'
  ParmVarDecl col:12 invalid p 'int'
```

#### 2.15 storage class on parameter
```c
void f(static int a);
void g(extern int a);
void h(register int a);
void k(auto int a);
void m(typedef int a);
```
```
t.c:1:8: error: invalid storage class specifier in function declarator  <err_invalid_storage_class_in_func_decl:Error>
t.c:2:8: error: invalid storage class specifier in function declarator  <err_invalid_storage_class_in_func_decl:Error>
t.c:4:8: error: invalid storage class specifier in function declarator  <err_invalid_storage_class_in_func_decl:Error>
t.c:5:8: error: invalid storage class specifier in function declarator  <err_invalid_storage_class_in_func_decl:Error>
```
-pedantic: same.
AST:
```
FunctionDecl col:6 f 'void (int)'
  ParmVarDecl col:19 a 'int'
FunctionDecl col:6 g 'void (int)'
  ParmVarDecl col:19 a 'int'
FunctionDecl col:6 h 'void (int)'
  ParmVarDecl col:21 a 'int' register
FunctionDecl col:6 k 'void (int)'
  ParmVarDecl col:17 a 'int'
FunctionDecl col:6 m 'void (int)'
  ParmVarDecl col:20 a 'int'
```

#### 2.16 identifier list (K&R) in declaration vs definition
```c
int f(a, b);
int g(a, b) int a; int b; { return a + b; }
int h(a) { return a; }
int k(a) int a; float c; { return a; }
```
```
t.c:1:7: error: a parameter list without types is only allowed in a function definition  <err_ident_list_in_fn_declaration:Error>
t.c:2:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]  <warn_non_prototype_changes_behavior:Warning>
t.c:3:7: error: parameter 'a' was not declared, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]  <ext_param_not_declared:ExtWarn>
      fix-it:{3:10-3:10}:"  int a;\n"
t.c:3:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]  <warn_non_prototype_changes_behavior:Warning>
t.c:4:23: error: parameter named 'c' is missing  <err_no_matching_param:Error>
t.c:4:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]  <warn_non_prototype_changes_behavior:Warning>
```
-pedantic: same.
`-std=c2x`:
```
t.c:1:7: error: unknown type name 'a'  <err_unknown_typename:Error>
t.c:1:10: error: unknown type name 'b'  <err_unknown_typename:Error>
t.c:2:7: error: unknown type name 'a'  <err_unknown_typename:Error>
t.c:2:10: error: unknown type name 'b'  <err_unknown_typename:Error>
t.c:2:12: error: expected ';' after top level declarator  <err_invalid_token_after_toplevel_declarator:Error>
      fix-it:{2:12-2:12}:";"
t.c:2:27: error: expected identifier or '('  <err_expected_either:Error>
t.c:3:7: error: unknown type name 'a'  <err_unknown_typename:Error>
t.c:4:7: error: unknown type name 'a'  <err_unknown_typename:Error>
t.c:4:9: error: expected ';' after top level declarator  <err_invalid_token_after_toplevel_declarator:Error>
      fix-it:{4:9-4:9}:";"
t.c:4:26: error: expected identifier or '('  <err_expected_either:Error>
```
AST:
```
FunctionDecl col:5 invalid f 'int ()'
FunctionDecl col:5 g 'int (int, int)'
  ParmVarDecl col:17 used a 'int'
  ParmVarDecl col:24 used b 'int'
FunctionDecl col:5 h 'int (int)'
  ParmVarDecl col:7 used a 'int'
FunctionDecl col:5 k 'int (int)'
  ParmVarDecl col:14 used a 'int'
```

#### 2.17 K&R definition: declaration for a non-parameter, parameter declared twice
```c
int f(a) int a; int a; { return a; }
```
```
t.c:1:21: error: redefinition of parameter 'a'  <err_param_redefinition:Error>
t.c:1:14: note: previous declaration is here  <note_previous_declaration:Note>
t.c:1:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]  <warn_non_prototype_changes_behavior:Warning>
```
-pedantic: same.
AST:
```
FunctionDecl col:5 f 'int (int)'
  ParmVarDecl col:14 used a 'int'
```

#### 2.18 abstract declarator problems: missing declarator name in file-scope object; function definition without name
```c
int;
int *;
int (void) { return 0; }
int [3];
```
```
t.c:1:1: warning: declaration does not declare anything [-Wmissing-declarations]  <ext_no_declarators:ExtWarn>
t.c:2:6: error: expected identifier or '('  <err_expected_either:Error>
t.c:3:6: error: expected identifier or '('  <err_expected_either:Error>
t.c:3:6: error: expected ')'  <err_expected:Error>
t.c:3:5: note: to match this '('  <note_matching:Note>
t.c:4:5: error: expected identifier or '('  <err_expected_either:Error>
```
-pedantic: same.
-pedantic-errors makes errors of: `1:1 declaration does not declare anything [-Wmissing-declarations]`

#### 2.19 function typedef used to define a function; function definition with typedef
```c
typedef int F(void);
F f { return 0; }
typedef int g(void) { return 0; }
```
```
t.c:2:4: error: expected ';' after top level declarator  <err_invalid_token_after_toplevel_declarator:Error>
      fix-it:{2:4-2:4}:";"
t.c:3:21: error: function definition declared 'typedef'  <err_function_declared_typedef:Error>
```
-pedantic: same.
AST:
```
TypedefDecl col:13 referenced F 'int (void)'
FunctionDecl col:3 f 'F':'int (void)'
FunctionDecl col:13 g 'int (void)'
```

#### 2.20 function definition: return type array/function, extern inline, param list via typedef
```c
int (*fp(void))[3] { return 0; }
typedef int F(void);
F *fpp(void) { return 0; }
```
```
(no diagnostics)
```
-pedantic: same.
AST:
```
FunctionDecl col:7 fp 'int (*(void))[3]'
TypedefDecl col:13 referenced F 'int (void)'
FunctionDecl col:4 fpp 'F *(void)'
```

#### 2.21 deeply nested declarator ok; old-style function with prototype param mix
```c
int (*(*(*(*a)[2])(int))[3])(void);
int f(int a, b);
```
```
t.c:2:14: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]  <ext_missing_type_specifier:ExtWarn>
      fix-it:{2:14-2:14}:"int"
```
-pedantic: same.
AST:
```
VarDecl col:13 a 'int (*(*(*(*)[2])(int))[3])(void)'
FunctionDecl col:5 f 'int (int, int)'
  ParmVarDecl col:11 a 'int'
  ParmVarDecl col:14 b 'int'
```

#### 2.22 variably modified type at file scope
```c
int n;
int (*p)[n];
typedef int T[n];
struct S { int a[n]; };
```
```
t.c:2:7: error: variably modified type declaration not allowed at file scope  <err_vm_decl_in_file_scope:Error>
t.c:3:13: error: variable length array declaration not allowed at file scope  <err_vla_decl_in_file_scope:Error>
t.c:4:16: error: fields must have a constant size: 'variable length array in structure' extension will never be supported  <err_typecheck_field_variable_size:Error>
```
-pedantic: same.
AST:
```
VarDecl col:5 used n 'int'
VarDecl col:7 invalid p 'int (*)[n]'
TypedefDecl col:13 invalid T 'int[n]'
RecordDecl col:8 invalid struct S definition
  FieldDecl col:16 invalid a 'int[n]'
```

#### 2.23 function type with no parameters, warnings: -Wstrict-prototypes on definition, -Wdeprecated-non-prototype
```c
int f();
int f(int a) { return a; }
int g() { return 0; }
```
```
t.c:1:5: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent definition [-Wdeprecated-non-prototype]  <warn_non_prototype_changes_behavior:Warning>
t.c:2:5: note: conflicting prototype is here  <note_conflicting_prototype:Note>
```
-pedantic adds:
```
t.c:1:6: warning: a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]  <warn_strict_prototypes:Extension>
      fix-it:{1:7-1:7}:"void"
t.c:3:6: warning: a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]  <warn_strict_prototypes:Extension>
      fix-it:{3:7-3:7}:"void"
```
-pedantic-errors makes errors of: `1:6 a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]`; `3:6 a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]`
`-Wall`:
```
t.c:1:5: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent definition [-Wdeprecated-non-prototype]  <warn_non_prototype_changes_behavior:Warning>
t.c:2:5: note: conflicting prototype is here  <note_conflicting_prototype:Note>
```
`-Wstrict-prototypes`:
```
t.c:1:6: warning: a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]  <warn_strict_prototypes:Extension>
      fix-it:{1:7-1:7}:"void"
t.c:1:5: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent definition [-Wdeprecated-non-prototype]  <warn_non_prototype_changes_behavior:Warning>
t.c:2:5: note: conflicting prototype is here  <note_conflicting_prototype:Note>
t.c:3:6: warning: a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]  <warn_strict_prototypes:Extension>
      fix-it:{3:7-3:7}:"void"
```
AST:
```
FunctionDecl col:5 f 'int ()'
FunctionDecl prev col:5 f 'int (int)'
  ParmVarDecl col:11 used a 'int'
FunctionDecl col:5 g 'int ()'
```

## 3. Redeclarations

#### 3.01 conflicting types: objects and functions
```c
int a;
long a;
int f(int);
int f(long);
int g(int);
long g(int);
extern int *p;
extern const int *p;
```
```
t.c:2:6: error: redefinition of 'a' with a different type: 'long' vs 'int'  <err_redefinition_different_type:Error>
t.c:1:5: note: previous definition is here  <note_previous_definition:Note>
t.c:4:5: error: conflicting types for 'f'  <err_conflicting_types:Error>
t.c:3:5: note: previous declaration is here  <note_previous_declaration:Note>
t.c:6:6: error: conflicting types for 'g'  <err_conflicting_types:Error>
t.c:5:5: note: previous declaration is here  <note_previous_declaration:Note>
t.c:8:19: error: redeclaration of 'p' with a different type: 'const int *' vs 'int *'  <err_redeclaration_different_type:Error>
t.c:7:13: note: previous declaration is here  <note_previous_declaration:Note>
```
-pedantic: same.
AST:
```
VarDecl col:5 a 'int'
VarDecl col:6 invalid a 'long'
FunctionDecl col:5 f 'int (int)'
  ParmVarDecl col:10 'int'
FunctionDecl col:5 invalid f 'int (long)'
  ParmVarDecl col:11 'long'
FunctionDecl col:5 g 'int (int)'
  ParmVarDecl col:10 'int'
FunctionDecl col:6 invalid g 'long (int)'
  ParmVarDecl col:11 'int'
VarDecl col:13 p 'int *' extern
VarDecl col:19 invalid p 'const int *' extern
```

#### 3.02 conflicting types: function vs object; typedef vs object; enumerator vs object
```c
int f(void);
int f;
int x;
int x(void);
typedef int T;
int T;
enum { E };
int E;
int y;
typedef int y;
```
```
t.c:2:5: error: redefinition of 'f' as different kind of symbol  <err_redefinition_different_kind:Error>
t.c:1:5: note: previous definition is here  <note_previous_definition:Note>
t.c:4:5: error: redefinition of 'x' as different kind of symbol  <err_redefinition_different_kind:Error>
t.c:3:5: note: previous definition is here  <note_previous_definition:Note>
t.c:6:5: error: redefinition of 'T' as different kind of symbol  <err_redefinition_different_kind:Error>
t.c:5:13: note: previous definition is here  <note_previous_definition:Note>
t.c:8:5: error: redefinition of 'E' as different kind of symbol  <err_redefinition_different_kind:Error>
t.c:7:8: note: previous definition is here  <note_previous_definition:Note>
t.c:10:13: error: redefinition of 'y' as different kind of symbol  <err_redefinition_different_kind:Error>
t.c:9:5: note: previous definition is here  <note_previous_definition:Note>
```
-pedantic: same.
AST:
```
FunctionDecl col:5 f 'int (void)'
VarDecl col:5 invalid f 'int'
VarDecl col:5 x 'int'
FunctionDecl col:5 invalid x 'int (void)'
TypedefDecl col:13 T 'int'
VarDecl col:5 invalid T 'int'
EnumDecl col:1
  EnumConstantDecl col:8 E 'int'
VarDecl col:5 invalid E 'int'
VarDecl col:5 y 'int'
TypedefDecl col:13 invalid y 'int'
```

#### 3.03 static after extern / non-static; extern after static; static function after non-static
```c
int a;
static int a;
extern int b;
static int b;
static int c;
extern int c;
static int d;
int d;
void f(void);
static void f(void);
static void g(void);
void g(void);
static void h(void);
extern void h(void);
```
```
t.c:2:12: error: static declaration of 'a' follows non-static declaration  <err_static_non_static:Error>
t.c:1:5: note: previous definition is here  <note_previous_definition:Note>
t.c:4:12: error: static declaration of 'b' follows non-static declaration  <err_static_non_static:Error>
t.c:3:12: note: previous declaration is here  <note_previous_declaration:Note>
t.c:8:5: error: non-static declaration of 'd' follows static declaration  <err_non_static_static:Error>
t.c:7:12: note: previous definition is here  <note_previous_definition:Note>
t.c:10:13: error: static declaration of 'f' follows non-static declaration  <err_static_non_static:Error>
t.c:9:6: note: previous declaration is here  <note_previous_declaration:Note>
```
-pedantic: same.
AST:
```
VarDecl col:5 a 'int'
VarDecl col:12 invalid a 'int' static
VarDecl col:12 b 'int' extern
VarDecl col:12 invalid b 'int' static
VarDecl col:12 c 'int' static
VarDecl prev col:12 c 'int' extern
VarDecl col:12 d 'int' static
VarDecl col:5 invalid d 'int'
FunctionDecl col:6 f 'void (void)'
FunctionDecl col:13 invalid f 'void (void)' static
FunctionDecl col:13 g 'void (void)' static
FunctionDecl prev col:6 g 'void (void)'
FunctionDecl col:13 h 'void (void)' static
FunctionDecl prev col:13 h 'void (void)' extern
```

#### 3.04 static after non-static: definition forms; block-scope extern after static
```c
int f(void);
static int f(void) { return 0; }
static int s;
void k(void) { extern int s; }
void m(void) { extern int t; }
static int t;
```
```
t.c:2:12: error: static declaration of 'f' follows non-static declaration  <err_static_non_static:Error>
t.c:1:5: note: previous declaration is here  <note_previous_declaration:Note>
t.c:6:12: error: static declaration of 't' follows non-static declaration  <err_static_non_static:Error>
t.c:5:27: note: previous declaration is here  <note_previous_declaration:Note>
```
-pedantic: same.
AST:
```
FunctionDecl col:5 f 'int (void)'
FunctionDecl col:12 invalid f 'int (void)' static
VarDecl col:12 s 'int' static
FunctionDecl col:6 k 'void (void)'
FunctionDecl col:6 m 'void (void)'
VarDecl col:12 invalid t 'int' static
```

#### 3.05 redefinition of an object (with initializers), of a function
```c
int a = 1;
int a = 2;
int b;
int b;
int b = 3;
int f(void) { return 0; }
int f(void) { return 1; }
```
```
t.c:2:5: error: redefinition of 'a'  <err_redefinition:Error>
t.c:1:5: note: previous definition is here  <note_previous_definition:Note>
t.c:7:5: error: redefinition of 'f'  <err_redefinition:Error>
t.c:6:5: note: previous definition is here  <note_previous_definition:Note>
```
-pedantic: same.
AST:
```
VarDecl col:5 a 'int' cinit
VarDecl prev col:5 invalid a 'int'
VarDecl col:5 b 'int'
VarDecl prev col:5 b 'int'
VarDecl prev col:5 b 'int' cinit
FunctionDecl col:5 f 'int (void)'
FunctionDecl prev col:5 invalid f 'int (void)'
```

#### 3.06 typedef redefinition: same type C11 vs C99 -pedantic; different type
```c
typedef int T;
typedef int T;
typedef long T;
typedef const int CT;
typedef int CT;
```
```
t.c:3:14: error: typedef redefinition with different types ('long' vs 'int')  <err_redefinition_different_typedef:Error>
t.c:2:13: note: previous definition is here  <note_previous_definition:Note>
t.c:5:13: error: typedef redefinition with different types ('int' vs 'const int')  <err_redefinition_different_typedef:Error>
t.c:4:19: note: previous definition is here  <note_previous_definition:Note>
```
-pedantic: same.
`-std=c99`:
```
t.c:2:13: warning: redefinition of typedef 'T' is a C11 feature [-Wtypedef-redefinition]  <ext_redefinition_of_typedef:ExtWarn>
t.c:1:13: note: previous definition is here  <note_previous_definition:Note>
t.c:3:14: error: typedef redefinition with different types ('long' vs 'int')  <err_redefinition_different_typedef:Error>
t.c:2:13: note: previous definition is here  <note_previous_definition:Note>
t.c:5:13: error: typedef redefinition with different types ('int' vs 'const int')  <err_redefinition_different_typedef:Error>
t.c:4:19: note: previous definition is here  <note_previous_definition:Note>
```
`-std=c99 -pedantic`:
```
t.c:2:13: warning: redefinition of typedef 'T' is a C11 feature [-Wtypedef-redefinition]  <ext_redefinition_of_typedef:ExtWarn>
t.c:1:13: note: previous definition is here  <note_previous_definition:Note>
t.c:3:14: error: typedef redefinition with different types ('long' vs 'int')  <err_redefinition_different_typedef:Error>
t.c:2:13: note: previous definition is here  <note_previous_definition:Note>
t.c:5:13: error: typedef redefinition with different types ('int' vs 'const int')  <err_redefinition_different_typedef:Error>
t.c:4:19: note: previous definition is here  <note_previous_definition:Note>
```
`-std=c89 -pedantic`:
```
t.c:2:13: warning: redefinition of typedef 'T' is a C11 feature [-Wtypedef-redefinition]  <ext_redefinition_of_typedef:ExtWarn>
t.c:1:13: note: previous definition is here  <note_previous_definition:Note>
t.c:3:14: error: typedef redefinition with different types ('long' vs 'int')  <err_redefinition_different_typedef:Error>
t.c:2:13: note: previous definition is here  <note_previous_definition:Note>
t.c:5:13: error: typedef redefinition with different types ('int' vs 'const int')  <err_redefinition_different_typedef:Error>
t.c:4:19: note: previous definition is here  <note_previous_definition:Note>
```
AST:
```
TypedefDecl col:13 T 'int'
TypedefDecl prev col:13 T 'int'
TypedefDecl col:14 invalid T 'long'
TypedefDecl col:19 CT 'const int'
TypedefDecl col:13 invalid CT 'int'
```

#### 3.07 typedef redefinition of a variably modified type
```c
void f(int n) { typedef int A[n]; typedef int A[n]; }
```
```
t.c:1:47: error: redefinition of typedef for variably-modified type 'int[n]'  <err_redefinition_variably_modified_typedef:Error>
t.c:1:29: note: previous definition is here  <note_previous_definition:Note>
```
-pedantic: same.
AST:
```
FunctionDecl col:6 f 'void (int)'
  ParmVarDecl col:12 used n 'int'
```

#### 3.08 tag redefinition; nested redefinition; union/struct/enum
```c
struct S { int a; };
struct S { int a; };
union U { int a; };
union U { int a; };
enum E { A };
enum E { B };
struct N { struct N { int x; } m; };
```
```
t.c:2:8: error: redefinition of 'S'  <err_redefinition:Error>
t.c:1:8: note: previous definition is here  <note_previous_definition:Note>
t.c:4:7: error: redefinition of 'U'  <err_redefinition:Error>
t.c:3:7: note: previous definition is here  <note_previous_definition:Note>
t.c:6:6: error: redefinition of 'E'  <err_redefinition:Error>
t.c:5:6: note: previous definition is here  <note_previous_definition:Note>
t.c:7:19: error: nested redefinition of 'N'  <err_nested_redefinition:Error>
t.c:7:8: note: previous definition is here  <note_previous_definition:Note>
```
-pedantic: same.
AST:
```
RecordDecl col:8 struct S definition
  FieldDecl col:16 a 'int'
RecordDecl col:8 invalid struct definition
  FieldDecl col:16 a 'int'
RecordDecl col:7 union U definition
  FieldDecl col:15 a 'int'
RecordDecl col:7 invalid union definition
  FieldDecl col:15 a 'int'
EnumDecl col:6 E
  EnumConstantDecl col:10 A 'int'
EnumDecl col:6 invalid
  EnumConstantDecl col:10 B 'int'
RecordDecl col:8 invalid struct N definition
  RecordDecl parent col:19 invalid struct definition
  FieldDecl col:32 invalid m 'struct (unnamed struct at t.c:7:19)':'struct (unnamed at t.c:7:19)'
```

#### 3.09 tag used with the wrong keyword
```c
struct S { int a; };
union S u;
struct T;
union T *p;
enum E { A };
struct E *q;
union U;
struct U { int a; };
```
```
t.c:2:1: error: use of 'S' with tag type that does not match previous declaration  <err_use_with_wrong_tag:Error>
      fix-it:{2:1-2:6}:"struct"
t.c:1:8: note: previous use is here  <note_previous_use:Note>
t.c:4:1: error: use of 'T' with tag type that does not match previous declaration  <err_use_with_wrong_tag:Error>
      fix-it:{4:1-4:6}:"struct"
t.c:3:8: note: previous use is here  <note_previous_use:Note>
t.c:6:1: error: use of 'E' with tag type that does not match previous declaration  <err_use_with_wrong_tag:Error>
t.c:5:6: note: previous use is here  <note_previous_use:Note>
t.c:8:1: error: use of 'U' with tag type that does not match previous declaration  <err_use_with_wrong_tag:Error>
      fix-it:{8:1-8:7}:"union"
t.c:7:7: note: previous use is here  <note_previous_use:Note>
```
-pedantic: same.
AST:
```
RecordDecl col:8 struct S definition
  FieldDecl col:16 a 'int'
VarDecl col:9 u 'union S':'struct S'
RecordDecl col:8 struct T
VarDecl col:10 p 'union T *'
EnumDecl col:6 E
  EnumConstantDecl col:10 A 'int'
RecordDecl col:8 invalid struct
VarDecl col:11 q 'struct (unnamed struct at t.c:6:8) *'
RecordDecl col:7 union U
RecordDecl prev col:8 union U definition
  FieldDecl col:16 a 'int'
```

#### 3.10 enumerator redefinition
```c
enum E1 { A, B };
enum E2 { B, C };
enum E3 { D, D };
int C;
```
```
t.c:2:11: error: redefinition of enumerator 'B'  <err_redefinition_of_enumerator:Error>
t.c:1:14: note: previous definition is here  <note_previous_definition:Note>
t.c:3:14: error: redefinition of enumerator 'D'  <err_redefinition_of_enumerator:Error>
t.c:3:11: note: previous definition is here  <note_previous_definition:Note>
t.c:4:5: error: redefinition of 'C' as different kind of symbol  <err_redefinition_different_kind:Error>
t.c:2:14: note: previous definition is here  <note_previous_definition:Note>
```
-pedantic: same.
AST:
```
EnumDecl col:6 E1
  EnumConstantDecl col:11 A 'int'
  EnumConstantDecl col:14 B 'int'
EnumDecl col:6 E2
  EnumConstantDecl col:14 C 'int'
EnumDecl col:6 E3
  EnumConstantDecl col:11 D 'int'
VarDecl col:5 invalid C 'int'
```

#### 3.11 incomplete array completed; conflicting sizes; composite types
```c
extern int a[];
int a[3];
extern int b[3];
int b[4];
int c[];
int c[5];
extern int (*d)[];
extern int (*d)[3];
extern int e[][3];
extern int e[2][];
```
```
t.c:4:5: error: redefinition of 'b' with a different type: 'int[4]' vs 'int[3]'  <err_redefinition_different_type:Error>
t.c:3:12: note: previous declaration is here  <note_previous_declaration:Note>
t.c:10:13: error: array has incomplete element type 'int[]'  <err_array_incomplete_or_sizeless_type:Error>
```
-pedantic: same.
AST:
```
VarDecl col:12 a 'int[]' extern
VarDecl prev col:5 a 'int[3]'
VarDecl col:12 b 'int[3]' extern
VarDecl col:5 invalid b 'int[4]'
VarDecl col:5 c 'int[]'
VarDecl prev col:5 c 'int[5]'
VarDecl col:14 d 'int (*)[]' extern
VarDecl prev col:14 d 'int (*)[3]' extern
VarDecl col:12 e 'int[][3]' extern
VarDecl col:12 invalid e 'int' extern
```

#### 3.12 composite types of functions: prototype after unprototyped and reverse
```c
int f();
int f(int);
int g(int);
int g();
int h();
int h(float);
int k(float);
int k();
int m();
int m(char);
int n();
int n(int, ...);
int o(a) float a; { return 0; }
int o(float);
int p(float);
int p(a) float a; { return 0; }
```
```
t.c:1:5: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent declaration [-Wdeprecated-non-prototype]  <warn_non_prototype_changes_behavior:Warning>
t.c:2:5: note: conflicting prototype is here  <note_conflicting_prototype:Note>
t.c:4:5: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a previous declaration [-Wdeprecated-non-prototype]  <warn_non_prototype_changes_behavior:Warning>
t.c:3:5: note: conflicting prototype is here  <note_conflicting_prototype:Note>
t.c:5:5: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent declaration [-Wdeprecated-non-prototype]  <warn_non_prototype_changes_behavior:Warning>
t.c:6:5: note: conflicting prototype is here  <note_conflicting_prototype:Note>
t.c:6:5: error: conflicting types for 'h'  <err_conflicting_types:Error>
t.c:5:5: note: previous declaration is here  <note_previous_declaration:Note>
t.c:8:5: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a previous declaration [-Wdeprecated-non-prototype]  <warn_non_prototype_changes_behavior:Warning>
t.c:7:5: note: conflicting prototype is here  <note_conflicting_prototype:Note>
t.c:8:5: error: conflicting types for 'k'  <err_conflicting_types:Error>
t.c:7:5: note: previous declaration is here  <note_previous_declaration:Note>
t.c:9:5: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent declaration [-Wdeprecated-non-prototype]  <warn_non_prototype_changes_behavior:Warning>
t.c:10:5: note: conflicting prototype is here  <note_conflicting_prototype:Note>
t.c:10:5: error: conflicting types for 'm'  <err_conflicting_types:Error>
t.c:9:5: note: previous declaration is here  <note_previous_declaration:Note>
t.c:11:5: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent declaration [-Wdeprecated-non-prototype]  <warn_non_prototype_changes_behavior:Warning>
t.c:12:5: note: conflicting prototype is here  <note_conflicting_prototype:Note>
t.c:12:5: error: conflicting types for 'n'  <err_conflicting_types:Error>
t.c:11:5: note: previous declaration is here  <note_previous_declaration:Note>
t.c:13:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]  <warn_non_prototype_changes_behavior:Warning>
t.c:13:5: warning: a function declaration without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]  <warn_non_prototype_changes_behavior:Warning>
t.c:14:5: note: conflicting prototype is here  <note_conflicting_prototype:Note>
t.c:14:5: error: conflicting types for 'o'  <err_conflicting_types:Error>
t.c:13:5: note: previous definition is here  <note_previous_definition:Note>
t.c:16:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]  <warn_non_prototype_changes_behavior:Warning>
t.c:16:16: warning: promoted type 'double' of K&R function parameter is not compatible with the parameter type 'float' declared in a previous prototype [-Wknr-promoted-parameter]  <ext_param_promoted_not_compatible_with_prototype:ExtWarn>
t.c:15:12: note: previous declaration is here  <note_previous_declaration:Note>
```
-pedantic adds:
```
t.c:1:6: warning: a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]  <warn_strict_prototypes:Extension>
      fix-it:{1:7-1:7}:"void"
t.c:4:6: warning: a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]  <warn_strict_prototypes:Extension>
      fix-it:{4:7-4:7}:"void"
t.c:5:6: warning: a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]  <warn_strict_prototypes:Extension>
      fix-it:{5:7-5:7}:"void"
t.c:8:6: warning: a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]  <warn_strict_prototypes:Extension>
      fix-it:{8:7-8:7}:"void"
t.c:9:6: warning: a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]  <warn_strict_prototypes:Extension>
      fix-it:{9:7-9:7}:"void"
t.c:11:6: warning: a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]  <warn_strict_prototypes:Extension>
      fix-it:{11:7-11:7}:"void"
```
-pedantic-errors makes errors of: `1:6 a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]`; `4:6 a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]`; `5:6 a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]`; `8:6 a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]`; `9:6 a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]`; `11:6 a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]`; `16:16 promoted type 'double' of K&R function parameter is not compatible with the parameter type 'float' declared in a previous prototype [-Wknr-promoted-parameter]`
AST:
```
FunctionDecl col:5 f 'int ()'
FunctionDecl prev col:5 f 'int (int)'
  ParmVarDecl col:10 'int'
FunctionDecl col:5 g 'int (int)'
  ParmVarDecl col:10 'int'
FunctionDecl prev col:5 g 'int (int)'
  ParmVarDecl> <invalid sloc> implicit 'int'
FunctionDecl col:5 h 'int ()'
FunctionDecl col:5 invalid h 'int (float)'
  ParmVarDecl col:12 'float'
FunctionDecl col:5 k 'int (float)'
  ParmVarDecl col:12 'float'
FunctionDecl col:5 invalid k 'int ()'
FunctionDecl col:5 m 'int ()'
FunctionDecl col:5 invalid m 'int (char)'
  ParmVarDecl col:11 'char'
FunctionDecl col:5 n 'int ()'
FunctionDecl col:5 invalid n 'int (int, ...)'
  ParmVarDecl col:10 'int'
FunctionDecl col:5 o 'int (double)'
  ParmVarDecl col:16 a 'float'
FunctionDecl col:5 invalid o 'int (float)'
  ParmVarDecl col:12 'float'
FunctionDecl col:5 p 'int (float)'
  ParmVarDecl col:12 'float'
FunctionDecl prev col:5 p 'int (float)'
  ParmVarDecl col:16 a 'float'
```

#### 3.13 unprototyped definition followed by a prototype that doesn't match
```c
int f(a) int a; { return a; }
int f(int, int);
int g(a, b) int a, b; { return a; }
int g(int);
```
```
t.c:1:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]  <warn_non_prototype_changes_behavior:Warning>
t.c:1:5: warning: a function declaration without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]  <warn_non_prototype_changes_behavior:Warning>
t.c:2:5: note: conflicting prototype is here  <note_conflicting_prototype:Note>
t.c:2:5: error: conflicting types for 'f'  <err_conflicting_types:Error>
t.c:1:5: note: previous definition is here  <note_previous_definition:Note>
t.c:3:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]  <warn_non_prototype_changes_behavior:Warning>
t.c:3:5: warning: a function declaration without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]  <warn_non_prototype_changes_behavior:Warning>
t.c:4:5: note: conflicting prototype is here  <note_conflicting_prototype:Note>
t.c:4:5: error: conflicting types for 'g'  <err_conflicting_types:Error>
t.c:3:5: note: previous definition is here  <note_previous_definition:Note>
```
-pedantic: same.
AST:
```
FunctionDecl col:5 f 'int (int)'
  ParmVarDecl col:14 used a 'int'
FunctionDecl col:5 invalid f 'int (int, int)'
  ParmVarDecl col:10 'int'
  ParmVarDecl col:15 'int'
FunctionDecl col:5 g 'int (int, int)'
  ParmVarDecl col:17 used a 'int'
  ParmVarDecl col:20 b 'int'
FunctionDecl col:5 invalid g 'int (int)'
  ParmVarDecl col:10 'int'
```

#### 3.14 redeclaration with different qualifiers on parameter (ignored), param array vs pointer
```c
int f(const int);
int f(int);
int g(int *);
int g(int []);
int h(int [3]);
int h(int [4]);
int k(void (*)(void));
int k(void (void));
```
```
(no diagnostics)
```
-pedantic: same.
AST:
```
FunctionDecl col:5 f 'int (const int)'
  ParmVarDecl col:16 'const int'
FunctionDecl prev col:5 f 'int (const int)'
  ParmVarDecl col:10 'int'
FunctionDecl col:5 g 'int (int *)'
  ParmVarDecl col:12 'int *'
FunctionDecl prev col:5 g 'int (int *)'
  ParmVarDecl col:11 'int *'
FunctionDecl col:5 h 'int (int *)'
  ParmVarDecl col:11 'int *'
FunctionDecl prev col:5 h 'int (int *)'
  ParmVarDecl col:11 'int *'
FunctionDecl col:5 k 'int (void (*)(void))'
  ParmVarDecl col:14 'void (*)(void)'
FunctionDecl prev col:5 k 'int (void (*)(void))'
  ParmVarDecl col:13 'void (*)(void)'
```

#### 3.15 _Noreturn / inline / extern inline mismatch, static inline
```c
void f(void);
_Noreturn void f(void);
inline void g(void);
void g(void) {}
static inline int h(void);
int h(void) { return 0; }
```
```
(no diagnostics)
```
-pedantic: same.
AST:
```
FunctionDecl col:6 f 'void (void)'
FunctionDecl prev col:16 f 'void (void)'
  C11NoReturnAttr
FunctionDecl col:13 g 'void (void)' inline
FunctionDecl prev col:6 g 'void (void)' implicit-inline
FunctionDecl col:19 h 'int (void)' static inline
FunctionDecl prev col:5 h 'int (void)' implicit-inline
```

#### 3.16 function redeclared at block scope with different type
```c
int f(int);
void g(void) { int f(long); }
void h(void) { extern long v; }
int v;
```
```
t.c:2:20: error: conflicting types for 'f'  <err_conflicting_types:Error>
t.c:1:5: note: previous declaration is here  <note_previous_declaration:Note>
t.c:4:5: error: redefinition of 'v' with a different type: 'int' vs 'long'  <err_redefinition_different_type:Error>
t.c:3:28: note: previous declaration is here  <note_previous_declaration:Note>
```
-pedantic: same.
AST:
```
FunctionDecl col:5 f 'int (int)'
  ParmVarDecl col:10 'int'
FunctionDecl col:6 g 'void (void)'
FunctionDecl col:6 h 'void (void)'
VarDecl col:5 invalid v 'int'
```

#### 3.17 tentative definitions: multiple OK; with incomplete type at end of TU
```c
int a;
int a;
struct S s;
static int z[];
```
```
t.c:3:10: error: tentative definition has type 'struct S' that is never completed  <err_tentative_def_incomplete_type:Error>
t.c:3:8: note: forward declaration of 'struct S'  <note_forward_declaration:Note>
t.c:4:12: warning: tentative array definition assumed to have one element  <warn_tentative_incomplete_array:Warning>
```
-pedantic: same.
AST:
```
VarDecl col:5 a 'int'
VarDecl prev col:5 a 'int'
RecordDecl col:8 struct S
VarDecl col:10 invalid s 'struct S'
VarDecl col:12 z 'int[1]' static
```

#### 3.18 extern with initializer at file scope; extern initialized after definition
```c
extern int a = 1;
int b = 1;
extern int b = 2;
```
```
t.c:1:12: warning: 'extern' variable has an initializer [-Wextern-initializer]  <warn_extern_init:Warning>
t.c:3:12: error: redefinition of 'b'  <err_redefinition:Error>
t.c:2:5: note: previous definition is here  <note_previous_definition:Note>
```
-pedantic: same.
AST:
```
VarDecl col:12 a 'int' extern cinit
VarDecl col:5 b 'int' cinit
VarDecl prev col:12 invalid b 'int' extern
```

#### 3.19 _Thread_local mismatch on redeclaration
```c
_Thread_local int a;
int a;
int b;
_Thread_local int b;
```
```
t.c:2:5: error: non-thread-local declaration of 'a' follows thread-local declaration  <err_non_thread_thread:Error>
t.c:1:19: note: previous definition is here  <note_previous_definition:Note>
t.c:4:19: error: thread-local declaration of 'b' follows non-thread-local declaration  <err_thread_non_thread:Error>
t.c:3:5: note: previous definition is here  <note_previous_definition:Note>
```
-pedantic: same.
AST:
```
VarDecl col:19 a 'int' tls
VarDecl prev col:5 a 'int'
VarDecl col:5 b 'int'
VarDecl prev col:19 b 'int' tls
```

#### 3.20 static local vs function in same scope; redefinition of a block-scope object
```c
void f(void) { int x; int x; static int y; extern int y; }
```
```
t.c:1:27: error: redefinition of 'x'  <err_redefinition:Error>
t.c:1:20: note: previous definition is here  <note_previous_definition:Note>
t.c:1:55: error: non-static declaration of 'y' follows static declaration  <err_non_static_static:Error>
t.c:1:41: note: previous definition is here  <note_previous_definition:Note>
```
-pedantic: same.
AST:
```
FunctionDecl col:6 f 'void (void)'
```

## 4. Structures, unions, enumerations

#### 4.01 duplicate member; duplicate through anonymous member
```c
struct S { int a; int a; };
struct T { int a; struct { int a; }; };
union U { int a; float a; };
```
```
t.c:1:23: error: duplicate member 'a'  <err_duplicate_member:Error>
t.c:1:16: note: previous declaration is here  <note_previous_declaration:Note>
t.c:2:32: error: member of anonymous struct redeclares 'a'  <err_anonymous_record_member_redecl:Error>
t.c:2:16: note: previous declaration is here  <note_previous_declaration:Note>
t.c:3:24: error: duplicate member 'a'  <err_duplicate_member:Error>
t.c:3:15: note: previous declaration is here  <note_previous_declaration:Note>
```
-pedantic: same.
AST:
```
RecordDecl col:8 invalid struct S definition
  FieldDecl col:16 a 'int'
RecordDecl col:8 invalid struct T definition
  FieldDecl col:16 a 'int'
  RecordDecl col:19 struct definition
  FieldDecl col:19 implicit invalid 'struct T::(anonymous at t.c:2:19)'
RecordDecl col:7 invalid union U definition
  FieldDecl col:15 a 'int'
```

#### 4.02 flexible array member not last; in a union; alone in a struct
```c
struct A { int f[]; int n; };
union U { int n; int f[]; };
struct B { int f[]; };
struct C { int n; int f[]; };
```
```
t.c:1:16: error: flexible array member 'f' with type 'int[]' is not at the end of struct  <err_flexible_array_not_at_end:Error>
t.c:1:25: note: next field declaration is here  <note_next_field_declaration:Note>
t.c:2:22: error: flexible array member 'f' in a union is not allowed  <err_flexible_array_union:Error>
t.c:3:16: error: flexible array member 'f' not allowed in otherwise empty struct  <err_flexible_array_empty_aggregate:Error>
```
-pedantic: same.
AST:
```
RecordDecl col:8 invalid struct A definition
  FieldDecl col:16 invalid f 'int[]'
  FieldDecl col:25 n 'int'
RecordDecl col:7 union U definition
  FieldDecl col:15 n 'int'
  FieldDecl col:22 f 'int[]'
RecordDecl col:8 struct B definition
  FieldDecl col:16 f 'int[]'
RecordDecl col:8 struct C definition
  FieldDecl col:16 n 'int'
  FieldDecl col:23 f 'int[]'
```

#### 4.03 struct with a FAM as a member (last, not last) or array element; in a union
```c
struct F { int n; int f[]; };
struct G { int x; struct F last; };
struct H { struct F notlast; int x; };
struct F arr[2];
union U { struct F f; int i; };
struct F obj;
struct F objinit = { 1, { 2, 3 } };
```
```
t.c:3:21: warning: field 'notlast' with variable sized type 'struct F' not at the end of a struct or class is a GNU extension [-Wgnu-variable-sized-type-not-at-end]  <ext_variable_sized_type_in_struct:ExtWarn>
```
-pedantic adds:
```
t.c:2:28: warning: 'last' may not be nested in a struct due to flexible array member [-Wflexible-array-extensions]  <ext_flexible_array_in_struct:Extension>
t.c:4:13: warning: 'struct F' may not be used as an array element due to flexible array member [-Wflexible-array-extensions]  <ext_flexible_array_in_array:Extension>
t.c:7:25: warning: flexible array initialization is a GNU extension [-Wgnu-flexible-array-initializer]  <ext_flexible_array_init:Extension>
t.c:1:23: note: initialized flexible array member 'f' is here  <note_flexible_array_member:Note>
```
-pedantic-errors makes errors of: `2:28 'last' may not be nested in a struct due to flexible array member [-Wflexible-array-extensions]`; `3:21 field 'notlast' with variable sized type 'struct F' not at the end of a struct or class is a GNU extension [-Wgnu-variable-sized-type-not-at-end]`; `4:13 'struct F' may not be used as an array element due to flexible array member [-Wflexible-array-extensions]`; `7:25 flexible array initialization is a GNU extension [-Wgnu-flexible-array-initializer]`
AST:
```
RecordDecl col:8 struct F definition
  FieldDecl col:16 n 'int'
  FieldDecl col:23 f 'int[]'
RecordDecl col:8 struct G definition
  FieldDecl col:16 x 'int'
  FieldDecl col:28 last 'struct F'
RecordDecl col:8 struct H definition
  FieldDecl col:21 notlast 'struct F'
  FieldDecl col:34 x 'int'
VarDecl col:10 arr 'struct F[2]'
RecordDecl col:7 union U definition
  FieldDecl col:20 f 'struct F'
  FieldDecl col:27 i 'int'
VarDecl col:10 obj 'struct F'
VarDecl col:10 objinit 'struct F' cinit
```

#### 4.04 zero-length arrays as members (pedantic), zero-length not last
```c
struct S { int n; int z[0]; };
struct T { int z[0]; int n; };
```
```
(no diagnostics)
```
-pedantic adds:
```
t.c:1:25: warning: zero size arrays are an extension [-Wzero-length-array]  <ext_typecheck_zero_array_size:Extension>
t.c:2:18: warning: zero size arrays are an extension [-Wzero-length-array]  <ext_typecheck_zero_array_size:Extension>
```
-pedantic-errors makes errors of: `1:25 zero size arrays are an extension [-Wzero-length-array]`; `2:18 zero size arrays are an extension [-Wzero-length-array]`
AST:
```
RecordDecl col:8 struct S definition
  FieldDecl col:16 n 'int'
  FieldDecl col:23 z 'int[0]'
RecordDecl col:8 struct T definition
  FieldDecl col:16 z 'int[0]'
  FieldDecl col:26 n 'int'
```

#### 4.05 empty struct / union (GNU extension), empty struct with only an unnamed bitfield
```c
struct E {};
union U {};
struct B { int : 0; };
struct C { int : 3; };
```
```
(no diagnostics)
```
-pedantic adds:
```
t.c:1:1: warning: empty struct is a GNU extension [-Wgnu-empty-struct]  <ext_empty_struct_union:Extension>
t.c:2:1: warning: empty union is a GNU extension [-Wgnu-empty-struct]  <ext_empty_struct_union:Extension>
t.c:3:1: warning: struct without named members is a GNU extension [-Wgnu-empty-struct]  <ext_no_named_members_in_struct_union:Extension>
t.c:4:1: warning: struct without named members is a GNU extension [-Wgnu-empty-struct]  <ext_no_named_members_in_struct_union:Extension>
```
-pedantic-errors makes errors of: `1:1 empty struct is a GNU extension [-Wgnu-empty-struct]`; `2:1 empty union is a GNU extension [-Wgnu-empty-struct]`; `3:1 struct without named members is a GNU extension [-Wgnu-empty-struct]`; `4:1 struct without named members is a GNU extension [-Wgnu-empty-struct]`
AST:
```
RecordDecl col:8 struct E definition
RecordDecl col:7 union U definition
RecordDecl col:8 struct B definition
  FieldDecl col:12 'int'
RecordDecl col:8 struct C definition
  FieldDecl col:12 'int'
```

#### 4.06 anonymous struct/union members (C11) and in C99 -pedantic
```c
struct S { int a; struct { int b; }; union { int c; float d; }; };
```
```
(no diagnostics)
```
-pedantic: same.
`-std=c99 -pedantic`:
```
t.c:1:19: warning: anonymous structs are a C11 extension [-Wc11-extensions]  <ext_c11_anonymous_struct:Extension>
t.c:1:38: warning: anonymous unions are a C11 extension [-Wc11-extensions]  <ext_anonymous_union:Extension>
```
AST:
```
RecordDecl col:8 struct S definition
  FieldDecl col:16 a 'int'
  RecordDecl col:19 struct definition
  FieldDecl col:19 implicit 'struct S::(anonymous at t.c:1:19)'
  IndirectFieldDecl col:32 implicit b 'int'
  RecordDecl col:38 union definition
  FieldDecl col:38 implicit 'union S::(anonymous at t.c:1:38)'
  IndirectFieldDecl col:50 implicit c 'int'
  IndirectFieldDecl col:59 implicit d 'float'
```

#### 4.07 unnamed member of a tag type: struct T; inside; struct with tag but no declarator; typedef'd struct no name
```c
struct T { int x; };
struct S { struct T; int y; };
typedef struct { int z; } TD;
struct S2 { TD; int y; };
struct S3 { struct U { int w; }; int y; };
```
```
t.c:2:12: warning: declaration does not declare anything [-Wmissing-declarations]  <ext_no_declarators:ExtWarn>
t.c:4:13: warning: declaration does not declare anything [-Wmissing-declarations]  <ext_no_declarators:ExtWarn>
t.c:5:13: warning: declaration does not declare anything [-Wmissing-declarations]  <ext_no_declarators:ExtWarn>
```
-pedantic: same.
-pedantic-errors makes errors of: `2:12 declaration does not declare anything [-Wmissing-declarations]`; `4:13 declaration does not declare anything [-Wmissing-declarations]`; `5:13 declaration does not declare anything [-Wmissing-declarations]`
`-fms-extensions`:
```
t.c:2:12: warning: anonymous structs are a Microsoft extension [-Wmicrosoft-anon-tag]  <ext_ms_anonymous_record:ExtWarn>
t.c:4:13: warning: anonymous structs are a Microsoft extension [-Wmicrosoft-anon-tag]  <ext_ms_anonymous_record:ExtWarn>
t.c:5:13: warning: anonymous structs are a Microsoft extension [-Wmicrosoft-anon-tag]  <ext_ms_anonymous_record:ExtWarn>
```
AST:
```
RecordDecl col:8 struct T definition
  FieldDecl col:16 x 'int'
RecordDecl col:8 struct S definition
  RecordDecl parent prev col:19 struct T
  FieldDecl col:26 y 'int'
RecordDecl col:9 struct definition
  FieldDecl col:22 z 'int'
TypedefDecl col:27 referenced TD 'struct TD':'TD'
RecordDecl col:8 struct S2 definition
  FieldDecl col:21 y 'int'
RecordDecl col:8 struct S3 definition
  RecordDecl parent col:20 struct U definition
  FieldDecl col:38 y 'int'
```

#### 4.08 declaration does not declare anything in struct: bare type member
```c
struct S { int; int y; };
struct S2 { const int; };
```
```
t.c:1:12: warning: declaration does not declare anything [-Wmissing-declarations]  <ext_no_declarators:ExtWarn>
t.c:2:13: warning: declaration does not declare anything [-Wmissing-declarations]  <ext_no_declarators:ExtWarn>
```
-pedantic adds:
```
t.c:2:1: warning: empty struct is a GNU extension [-Wgnu-empty-struct]  <ext_empty_struct_union:Extension>
```
-pedantic-errors makes errors of: `1:12 declaration does not declare anything [-Wmissing-declarations]`; `2:13 declaration does not declare anything [-Wmissing-declarations]`; `2:1 empty struct is a GNU extension [-Wgnu-empty-struct]`
AST:
```
RecordDecl col:8 struct S definition
  FieldDecl col:21 y 'int'
RecordDecl col:8 struct S2 definition
```

#### 4.09 bit-field: width exceeds type, negative, zero-width named, non-integer type
```c
struct S {
  int a : 33;
  int b : -1;
  int c : 0;
  float d : 3;
  int *e : 3;
  char f : 9;
  long long g : 65;
};
```
```
t.c:2:7: error: width of bit-field 'a' (33 bits) exceeds the width of its type (32 bits)  <err_bitfield_width_exceeds_type_width:Error>
t.c:3:7: error: bit-field 'b' has negative width (-1)  <err_bitfield_has_negative_width:Error>
t.c:4:7: error: named bit-field 'c' has zero width  <err_bitfield_has_zero_width:Error>
t.c:5:9: error: bit-field 'd' has non-integral type 'float'  <err_not_integral_type_bitfield:Error>
t.c:6:8: error: bit-field 'e' has non-integral type 'int *'  <err_not_integral_type_bitfield:Error>
t.c:7:8: error: width of bit-field 'f' (9 bits) exceeds the width of its type (8 bits)  <err_bitfield_width_exceeds_type_width:Error>
t.c:8:13: error: width of bit-field 'g' (65 bits) exceeds the width of its type (64 bits)  <err_bitfield_width_exceeds_type_width:Error>
```
-pedantic: same.
AST:
```
RecordDecl line:1:8 invalid struct S definition
  FieldDecl col:7 invalid a 'int'
  FieldDecl col:7 invalid b 'int'
  FieldDecl col:7 invalid c 'int'
  FieldDecl col:9 invalid d 'float'
  FieldDecl col:8 invalid e 'int *'
  FieldDecl col:8 invalid f 'char'
  FieldDecl col:13 invalid g 'long long'
```

#### 4.10 bit-field: _Bool width > 1, width not constant, enum bit-field, typedef'd int, signedness
```c
int n;
enum E { X, Y };
struct S {
  _Bool a : 2;
  _Bool b : 1;
  int c : n;
  enum E d : 1;
  unsigned e : 32;
  long f : 40;
  short g : 17;
  int h : 2.0;
};
```
```
t.c:4:9: error: width of bit-field 'a' (2 bits) exceeds the width of its type (1 bit)  <err_bitfield_width_exceeds_type_width:Error>
t.c:6:11: error: expression is not an integer constant expression  <err_expr_not_ice:Error>
t.c:10:9: error: width of bit-field 'g' (17 bits) exceeds the width of its type (16 bits)  <err_bitfield_width_exceeds_type_width:Error>
t.c:11:11: error: integer constant expression must have integer type, not 'double'  <err_ice_not_integral:Error>
```
-pedantic: same.
AST:
```
VarDecl col:5 used n 'int'
EnumDecl col:6 E
  EnumConstantDecl col:10 X 'int'
  EnumConstantDecl col:13 Y 'int'
RecordDecl line:3:8 invalid struct S definition
  FieldDecl col:9 invalid a '_Bool'
  FieldDecl col:9 b '_Bool'
  FieldDecl col:7 invalid c 'int'
  FieldDecl col:10 d 'enum E'
  FieldDecl col:12 e 'unsigned int'
  FieldDecl col:8 f 'long'
  FieldDecl col:9 invalid g 'short'
  FieldDecl col:7 invalid h 'int'
```

#### 4.11 bit-field types beyond int: long, char, enum in -pedantic
```c
struct S { char a : 3; long b : 4; unsigned long long c : 5; enum { Z } d : 2; _Bool e : 1; };
```
```
(no diagnostics)
```
-pedantic: same.
AST:
```
RecordDecl col:8 struct S definition
  FieldDecl col:17 a 'char'
  FieldDecl col:29 b 'long'
  FieldDecl col:55 c 'unsigned long long'
  EnumDecl col:62
  FieldDecl col:73 d 'enum (unnamed enum at t.c:1:62)':'enum S::(unnamed at t.c:1:62)'
  FieldDecl col:86 e '_Bool'
```

#### 4.12 bit-field at file scope / on a parameter
```c
int x : 3;
void f(int p : 3);
```
```
t.c:1:7: error: expected ';' after top level declarator  <err_invalid_token_after_toplevel_declarator:Error>
      fix-it:{1:7-1:8}:";"
t.c:1:9: error: expected identifier or '('  <err_expected_either:Error>
t.c:2:14: error: expected ')'  <err_expected:Error>
t.c:2:7: note: to match this '('  <note_matching:Note>
```
-pedantic: same.
AST:
```
VarDecl col:5 x 'int'
FunctionDecl col:6 f 'void (int)'
  ParmVarDecl col:12 p 'int'
```

#### 4.13 enum with no enumerators; trailing comma (C89 pedantic)
```c
enum E {};
enum F { A, };
```
```
t.c:1:9: error: use of empty enum  <err_empty_enum:Error>
```
-pedantic: same.
`-std=c89 -pedantic`:
```
t.c:1:9: error: use of empty enum  <err_empty_enum:Error>
t.c:2:11: warning: commas at the end of enumerator lists are a C99-specific feature [-Wc99-extensions]  <ext_enumerator_list_comma_c:Extension>
      fix-it:{2:11-2:12}:""
```
AST:
```
EnumDecl col:6 E
EnumDecl col:6 F
  EnumConstantDecl col:10 A 'int'
```

#### 4.14 enumerator values beyond int; negative beyond int
```c
enum E { A = 0x80000000 };
enum F { B = 0x7fffffff, C };
enum G { D = -2147483649LL };
enum H { E1 = 0xffffffffffffffffULL };
enum I { F1 = 0x7fffffffffffffffLL, F2 };
```
```
t.c:2:26: warning: overflow in enumeration value  <warn_enum_value_overflow:Warning>
t.c:5:37: warning: incremented enumerator value 9223372036854775808 is not representable in the largest integer type [-Wenum-too-large]  <ext_enumerator_increment_too_large:ExtWarn>
```
-pedantic adds:
```
t.c:1:10: warning: ISO C restricts enumerator values to range of 'int' (2147483648 is too large) [-Wpedantic]  <ext_enum_value_not_int:Extension>
t.c:3:10: warning: ISO C restricts enumerator values to range of 'int' (-2147483649 is too small) [-Wpedantic]  <ext_enum_value_not_int:Extension>
t.c:4:10: warning: ISO C restricts enumerator values to range of 'int' (18446744073709551615 is too large) [-Wpedantic]  <ext_enum_value_not_int:Extension>
t.c:5:10: warning: ISO C restricts enumerator values to range of 'int' (9223372036854775807 is too large) [-Wpedantic]  <ext_enum_value_not_int:Extension>
```
-pedantic-errors makes errors of: `1:10 ISO C restricts enumerator values to range of 'int' (2147483648 is too large) [-Wpedantic]`; `3:10 ISO C restricts enumerator values to range of 'int' (-2147483649 is too small) [-Wpedantic]`; `4:10 ISO C restricts enumerator values to range of 'int' (18446744073709551615 is too large) [-Wpedantic]`; `5:10 ISO C restricts enumerator values to range of 'int' (9223372036854775807 is too large) [-Wpedantic]`; `5:37 incremented enumerator value 9223372036854775808 is not representable in the largest integer type [-Wenum-too-large]`
AST:
```
EnumDecl col:6 E
  EnumConstantDecl col:10 A 'unsigned int'
EnumDecl col:6 F
  EnumConstantDecl col:10 B 'int'
  EnumConstantDecl col:26 C 'unsigned int'
EnumDecl col:6 G
  EnumConstantDecl col:10 D 'long'
EnumDecl col:6 H
  EnumConstantDecl col:10 E1 'unsigned long'
EnumDecl col:6 I
  EnumConstantDecl col:10 F1 'long'
  EnumConstantDecl col:37 F2 'long'
```

#### 4.15 enumerator value non-constant / non-integer
```c
int n;
enum E { A = n };
enum F { B = 1.5 };
enum G { C = "x" };
```
```
t.c:2:14: error: expression is not an integer constant expression  <err_expr_not_ice:Error>
t.c:3:14: error: integer constant expression must have integer type, not 'double'  <err_ice_not_integral:Error>
t.c:4:14: error: integer constant expression must have integer type, not 'char[2]'  <err_ice_not_integral:Error>
```
-pedantic: same.
AST:
```
VarDecl col:5 used n 'int'
EnumDecl col:6 E
  EnumConstantDecl col:10 A 'int'
EnumDecl col:6 F
  EnumConstantDecl col:10 B 'int'
EnumDecl col:6 G
  EnumConstantDecl col:10 C 'int'
```

#### 4.16 forward-declared enum; use of undeclared enum in a declaration
```c
enum E;
enum F *p;
enum G g;
enum E { A };
```
```
t.c:3:8: error: tentative definition has type 'enum G' that is never completed  <err_tentative_def_incomplete_type:Error>
t.c:3:6: note: forward declaration of 'enum G'  <note_forward_declaration:Note>
```
-pedantic adds:
```
t.c:1:6: warning: ISO C forbids forward references to 'enum' types [-Wpedantic]  <ext_forward_ref_enum:Extension>
t.c:2:6: warning: ISO C forbids forward references to 'enum' types [-Wpedantic]  <ext_forward_ref_enum:Extension>
t.c:3:6: warning: ISO C forbids forward references to 'enum' types [-Wpedantic]  <ext_forward_ref_enum:Extension>
```
-pedantic-errors makes errors of: `1:6 ISO C forbids forward references to 'enum' types [-Wpedantic]`; `2:6 ISO C forbids forward references to 'enum' types [-Wpedantic]`; `3:6 ISO C forbids forward references to 'enum' types [-Wpedantic]`
AST:
```
EnumDecl col:6 E
EnumDecl col:6 F
VarDecl col:9 p 'enum F *'
EnumDecl col:6 G
VarDecl col:8 invalid g 'enum G'
EnumDecl prev col:6 E
  EnumConstantDecl col:10 A 'int'
```

#### 4.17 incomplete type members; member of function type; member of void type
```c
struct I;
struct S { struct I m; };
struct T { void f(void); };
struct U { void v; };
struct V { struct V self; };
struct W { int arr[]; int x[]; };
```
```
t.c:2:21: error: field has incomplete type 'struct I'  <err_field_incomplete_or_sizeless:Error>
t.c:1:8: note: forward declaration of 'struct I'  <note_forward_declaration:Note>
t.c:3:17: error: field 'f' declared as a function  <err_field_declared_as_function:Error>
t.c:4:17: error: field has incomplete type 'void'  <err_field_incomplete_or_sizeless:Error>
t.c:5:21: error: field has incomplete type 'struct V'  <err_field_incomplete_or_sizeless:Error>
t.c:5:8: note: definition of 'struct V' is not complete until the closing '}'  <note_type_being_defined:Note>
t.c:6:16: error: flexible array member 'arr' with type 'int[]' is not at the end of struct  <err_flexible_array_not_at_end:Error>
t.c:6:27: note: next field declaration is here  <note_next_field_declaration:Note>
t.c:6:27: error: flexible array member 'x' not allowed in otherwise empty struct  <err_flexible_array_empty_aggregate:Error>
```
-pedantic: same.
AST:
```
RecordDecl col:8 struct I
RecordDecl col:8 invalid struct S definition
  FieldDecl col:21 invalid m 'struct I'
RecordDecl col:8 invalid struct T definition
  FieldDecl col:17 invalid f 'void (void)'
RecordDecl col:8 invalid struct U definition
  FieldDecl col:17 invalid v 'void'
RecordDecl col:8 invalid struct V definition
  FieldDecl col:21 invalid self 'struct V'
RecordDecl col:8 invalid struct W definition
  FieldDecl col:16 invalid arr 'int[]'
  FieldDecl col:27 x 'int[]'
```

#### 4.18 storage class / inline / typedef on a member
```c
struct S { static int a; extern int b; typedef int T; register int c; };
```
```
t.c:1:12: error: type name does not allow storage class to be specified  <err_typename_invalid_storageclass:Error>
t.c:1:26: error: type name does not allow storage class to be specified  <err_typename_invalid_storageclass:Error>
t.c:1:40: error: type name does not allow storage class to be specified  <err_typename_invalid_storageclass:Error>
t.c:1:55: error: type name does not allow storage class to be specified  <err_typename_invalid_storageclass:Error>
```
-pedantic: same.
AST:
```
RecordDecl col:8 struct S definition
  FieldDecl col:23 a 'int'
  FieldDecl col:37 b 'int'
  FieldDecl col:52 T 'int'
  FieldDecl col:68 c 'int'
```

#### 4.19 struct definition in a parameter list; in a return type; in a cast-free sizeof (warnings)
```c
void f(struct P { int x; } p);
struct R { int y; } g(void);
void h(struct Q *q);
```
```
t.c:1:15: warning: declaration of 'struct P' will not be visible outside of this function [-Wvisibility]  <warn_decl_in_param_list:Warning>
t.c:3:15: warning: declaration of 'struct Q' will not be visible outside of this function [-Wvisibility]  <warn_decl_in_param_list:Warning>
```
-pedantic: same.
AST:
```
FunctionDecl col:6 f 'void (struct P)'
  ParmVarDecl col:28 p 'struct P'
RecordDecl col:8 struct R definition
  FieldDecl col:16 y 'int'
FunctionDecl col:21 g 'struct R (void)'
FunctionDecl col:6 h 'void (struct Q *)'
  ParmVarDecl col:18 q 'struct Q *'
```

#### 4.20 missing member name: struct with only type, declaration with qualifiers only
```c
struct S { int x; } ;
struct { int y; };
union { int z; };
```
```
t.c:2:1: warning: declaration does not declare anything [-Wmissing-declarations]  <ext_no_declarators:ExtWarn>
t.c:3:1: warning: declaration does not declare anything [-Wmissing-declarations]  <ext_no_declarators:ExtWarn>
```
-pedantic: same.
-pedantic-errors makes errors of: `2:1 declaration does not declare anything [-Wmissing-declarations]`; `3:1 declaration does not declare anything [-Wmissing-declarations]`
AST:
```
RecordDecl col:8 struct S definition
  FieldDecl col:16 x 'int'
RecordDecl col:1 struct definition
  FieldDecl col:14 y 'int'
RecordDecl col:1 union definition
  FieldDecl col:13 z 'int'
```

#### 4.21 member alignment: _Alignas in a member, packed with aligned member
```c
struct S { _Alignas(16) char c; };
struct T { _Alignas(2) int i; };
```
```
t.c:2:12: error: requested alignment is less than minimum alignment of 4 for type 'int'  <err_alignas_underaligned:Error>
```
-pedantic: same.
AST:
```
RecordDecl col:8 struct S definition
  FieldDecl col:30 c 'char'
RecordDecl col:8 struct T definition
  FieldDecl col:28 i 'int'
```

#### 4.22 flexible array member in struct with only FAM plus anonymous struct; FAM in anonymous struct
```c
struct S { int n; struct { int m; int f[]; }; };
struct T { int n; union { int a; int f[]; }; };
```
```
t.c:2:38: error: flexible array member 'f' in a union is not allowed  <err_flexible_array_union:Error>
```
-pedantic adds:
```
t.c:1:19: warning: '' may not be nested in a struct due to flexible array member [-Wflexible-array-extensions]  <ext_flexible_array_in_struct:Extension>
t.c:2:19: warning: '' may not be nested in a struct due to flexible array member [-Wflexible-array-extensions]  <ext_flexible_array_in_struct:Extension>
```
-pedantic-errors makes errors of: `1:19 '' may not be nested in a struct due to flexible array member [-Wflexible-array-extensions]`; `2:19 '' may not be nested in a struct due to flexible array member [-Wflexible-array-extensions]`
AST:
```
RecordDecl col:8 struct S definition
  FieldDecl col:16 n 'int'
  RecordDecl col:19 struct definition
  FieldDecl col:19 implicit 'struct S::(anonymous at t.c:1:19)'
  IndirectFieldDecl col:32 implicit m 'int'
  IndirectFieldDecl col:39 implicit f 'int[]'
RecordDecl col:8 struct T definition
  FieldDecl col:16 n 'int'
  RecordDecl col:19 union definition
  FieldDecl col:19 implicit 'union T::(anonymous at t.c:2:19)'
  IndirectFieldDecl col:31 implicit a 'int'
  IndirectFieldDecl col:38 implicit f 'int[]'
```

#### 4.23 FAM of incomplete type / of VLA-ish; array of struct with FAM as member of struct
```c
struct F { int n; int f[]; };
struct S { struct F arr[2]; };
struct G { int n; struct I f[]; };
```
```
t.c:3:29: error: array has incomplete element type 'struct I'  <err_array_incomplete_or_sizeless_type:Error>
t.c:3:26: note: forward declaration of 'struct I'  <note_forward_declaration:Note>
```
-pedantic adds:
```
t.c:2:24: warning: 'struct F' may not be used as an array element due to flexible array member [-Wflexible-array-extensions]  <ext_flexible_array_in_array:Extension>
```
-pedantic-errors makes errors of: `2:24 'struct F' may not be used as an array element due to flexible array member [-Wflexible-array-extensions]`
AST:
```
RecordDecl col:8 struct F definition
  FieldDecl col:16 n 'int'
  FieldDecl col:23 f 'int[]'
RecordDecl col:8 struct S definition
  FieldDecl col:21 arr 'struct F[2]'
RecordDecl col:8 invalid struct G definition
  FieldDecl col:16 n 'int'
  RecordDecl parent col:26 struct I
  FieldDecl col:28 invalid f 'int'
```

#### 4.24 enum underlying: enumerator using previous enumerator; enumerator referencing its own enum incomplete in sizeof
```c
enum E { A = 1, B = A + 1, C = sizeof(enum E) };
```
```
t.c:1:32: error: invalid application of 'sizeof' to an incomplete type 'enum E'  <err_sizeof_alignof_incomplete_or_sizeless_type:Error>
t.c:1:6: note: definition of 'enum E' is not complete until the closing '}'  <note_type_being_defined:Note>
```
-pedantic: same.
AST:
```
EnumDecl col:6 E
  EnumConstantDecl col:10 referenced A 'int'
  EnumConstantDecl col:17 B 'int'
  EnumConstantDecl col:28 C 'int'
```

#### 4.25 struct definition with no members but a semicolon; extra semicolon in struct (pedantic)
```c
struct S { int a;; };
struct T { ; };
;
```
```
(no diagnostics)
```
-pedantic adds:
```
t.c:1:18: warning: extra ';' inside a struct [-Wextra-semi]  <ext_extra_semi:Extension>
      fix-it:{1:18-1:19}:""
t.c:2:12: warning: extra ';' inside a struct [-Wextra-semi]  <ext_extra_semi:Extension>
      fix-it:{2:12-2:14}:""
t.c:2:1: warning: empty struct is a GNU extension [-Wgnu-empty-struct]  <ext_empty_struct_union:Extension>
t.c:3:1: warning: extra ';' outside of a function [-Wextra-semi]  <ext_extra_semi:Extension>
      fix-it:{3:1-3:2}:""
```
-pedantic-errors makes errors of: `1:18 extra ';' inside a struct [-Wextra-semi]`; `2:12 extra ';' inside a struct [-Wextra-semi]`; `2:1 empty struct is a GNU extension [-Wgnu-empty-struct]`; `3:1 extra ';' outside of a function [-Wextra-semi]`
AST:
```
RecordDecl col:8 struct S definition
  FieldDecl col:16 a 'int'
RecordDecl col:8 struct T definition
EmptyDecl col:1
```

#### 4.26 GNU folding: offsetof-like expressions in array sizes, enum values, bit-field widths, _Static_assert, _Alignas, static initializers
```c
struct S { int a; int m; };
int a[(unsigned long)&((struct S *)0)->m];
enum { E = (unsigned long)&((struct S *)0)->m };
struct T { int bf : (unsigned long)&((struct S *)0)->m; };
_Static_assert((unsigned long)&((struct S *)0)->m == 4, "x");
_Alignas((unsigned long)&((struct S *)0)->m) int b;
unsigned long c = (unsigned long)&((struct S *)0)->m;
int d[__builtin_offsetof(struct S, m)];
```
```
t.c:2:5: warning: variable length array folded to constant array as an extension [-Wgnu-folding-constant]  <ext_vla_folded_to_constant:ExtWarn>
t.c:6:10: error: 'aligned' attribute requires integer constant  <err_aligned_attribute_argument_not_int:Error>
t.c:6:10: note: this conversion is not allowed in a constant expression  <note_constexpr_invalid_cast:Note>
```
-pedantic adds:
```
t.c:3:12: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension [-Wgnu-folding-constant]  <ext_expr_not_ice:Extension>
t.c:3:12: note: this conversion is not allowed in a constant expression  <note_constexpr_invalid_cast:Note>
t.c:4:21: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension [-Wgnu-folding-constant]  <ext_expr_not_ice:Extension>
t.c:4:21: note: this conversion is not allowed in a constant expression  <note_constexpr_invalid_cast:Note>
t.c:5:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension [-Wgnu-folding-constant]  <ext_expr_not_ice:Extension>
t.c:5:16: note: this conversion is not allowed in a constant expression  <note_constexpr_invalid_cast:Note>
```
-pedantic-errors makes errors of: `2:5 variable length array folded to constant array as an extension [-Wgnu-folding-constant]`; `3:12 expression is not an integer constant expression; folding it to a constant is a GNU extension [-Wgnu-folding-constant]`; `4:21 expression is not an integer constant expression; folding it to a constant is a GNU extension [-Wgnu-folding-constant]`; `5:16 expression is not an integer constant expression; folding it to a constant is a GNU extension [-Wgnu-folding-constant]`
AST:
```
RecordDecl col:8 struct S definition
  FieldDecl col:16 a 'int'
  FieldDecl col:23 referenced m 'int'
VarDecl col:5 a 'int[4]'
EnumDecl col:1
  EnumConstantDecl col:8 E 'int'
RecordDecl col:8 struct T definition
  FieldDecl col:16 bf 'int'
StaticAssertDecl col:1
VarDecl col:50 b 'int'
VarDecl col:15 c 'unsigned long' cinit
VarDecl col:5 d 'int[4]'
```

#### 4.27 GNU folding: floating casts and comma/conditional in ICE contexts
```c
int a[(int)1.5];
int b[(int)(2.0 * 3)];
enum { E = (int)2.5 };
int c[(1, 2)];
int n;
int d[1 ? 2 : n];
struct T { int bf : (int)3.0; };
```
```
t.c:2:5: warning: variable length array folded to constant array as an extension [-Wgnu-folding-constant]  <ext_vla_folded_to_constant:ExtWarn>
t.c:4:8: warning: left operand of comma operator has no effect [-Wunused-value]  <warn_unused_comma_left_operand:Warning>
t.c:4:5: warning: variable length array folded to constant array as an extension [-Wgnu-folding-constant]  <ext_vla_folded_to_constant:ExtWarn>
t.c:6:5: warning: variable length array folded to constant array as an extension [-Wgnu-folding-constant]  <ext_vla_folded_to_constant:ExtWarn>
```
-pedantic: same.
-pedantic-errors makes errors of: `2:5 variable length array folded to constant array as an extension [-Wgnu-folding-constant]`; `4:5 variable length array folded to constant array as an extension [-Wgnu-folding-constant]`; `6:5 variable length array folded to constant array as an extension [-Wgnu-folding-constant]`
AST:
```
VarDecl col:5 a 'int[1]'
VarDecl col:5 b 'int[6]'
EnumDecl col:1
  EnumConstantDecl col:8 E 'int'
VarDecl col:5 c 'int[2]'
VarDecl col:5 used n 'int'
VarDecl col:5 d 'int[2]'
RecordDecl col:8 struct T definition
  FieldDecl col:16 bf 'int'
```

#### 4.28 GNU folding in block scope (VLA folded to constant)
```c
void f(void) { int a[(int)2.0]; static int b[(int)2.0]; }
struct S { int m; };
void g(void) { int c[(unsigned long)&((struct S *)0)->m + 1]; }
```
```
(no diagnostics)
```
-pedantic: same.
AST:
```
FunctionDecl col:6 f 'void (void)'
RecordDecl col:8 struct S definition
  FieldDecl col:16 referenced m 'int'
FunctionDecl col:6 g 'void (void)'
```

## 5. _Static_assert

#### 5.01 failing with message, without message (C2x feature in C11), true
```c
_Static_assert(0, "boom");
_Static_assert(1 == 2, "one is " "not two");
_Static_assert(0);
_Static_assert(1, "ok");
```
```
t.c:1:16: error: static assertion failed: boom  <err_static_assert_failed:Error>
t.c:2:16: error: static assertion failed due to requirement '1 == 2': one is not two  <err_static_assert_requirement_failed:Error>
t.c:3:17: warning: '_Static_assert' with no message is a C23 extension [-Wc23-extensions]  <ext_c_static_assert_no_message:ExtWarn>
      fix-it:{3:17-3:17}:", \"\""
t.c:3:16: error: static assertion failed  <err_static_assert_failed:Error>
```
-pedantic: same.
-pedantic-errors makes errors of: `3:17 '_Static_assert' with no message is a C23 extension [-Wc23-extensions]`
`-std=c2x`:
```
t.c:1:16: error: static assertion failed: boom  <err_static_assert_failed:Error>
t.c:2:16: error: static assertion failed due to requirement '1 == 2': one is not two  <err_static_assert_requirement_failed:Error>
t.c:3:16: error: static assertion failed  <err_static_assert_failed:Error>
```
AST:
```
StaticAssertDecl col:1
StaticAssertDecl col:1
StaticAssertDecl col:1
StaticAssertDecl col:1
```

#### 5.02 failing with expression showing values; with comparison of sizeof
```c
_Static_assert(sizeof(int) == 8, "int is 8");
_Static_assert(sizeof(long) + 1 == 2, "x");
enum { N = 3 };
_Static_assert(N == 4, "N");
```
```
t.c:1:16: error: static assertion failed due to requirement 'sizeof(int) == 8': int is 8  <err_static_assert_requirement_failed:Error>
t.c:1:28: note: expression evaluates to '4 == 8'  <note_expr_evaluates_to:Note>
t.c:2:16: error: static assertion failed due to requirement 'sizeof(long) + 1 == 2': x  <err_static_assert_requirement_failed:Error>
t.c:2:33: note: expression evaluates to '9 == 2'  <note_expr_evaluates_to:Note>
t.c:4:16: error: static assertion failed due to requirement 'N == 4': N  <err_static_assert_requirement_failed:Error>
t.c:4:18: note: expression evaluates to '3 == 4'  <note_expr_evaluates_to:Note>
```
-pedantic: same.
AST:
```
StaticAssertDecl col:1
StaticAssertDecl col:1
EnumDecl col:1
  EnumConstantDecl col:8 referenced N 'int'
StaticAssertDecl col:1
```

#### 5.03 non-constant condition; non-integer condition; message not a string
```c
int n;
_Static_assert(n, "x");
_Static_assert(1.0, "x");
_Static_assert(1, x);
_Static_assert(1, 3);
```
```
t.c:2:16: error: static assertion expression is not an integral constant expression  <err_static_assert_expression_is_not_constant:Error>
t.c:4:19: error: expected string literal for diagnostic message in static_assert  <err_expected_string_literal:Error>
t.c:5:19: error: expected string literal for diagnostic message in static_assert  <err_expected_string_literal:Error>
```
-pedantic adds:
```
t.c:3:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension [-Wgnu-folding-constant]  <ext_expr_not_ice:Extension>
```
-pedantic-errors makes errors of: `3:16 expression is not an integer constant expression; folding it to a constant is a GNU extension [-Wgnu-folding-constant]`
AST:
```
VarDecl col:5 used n 'int'
StaticAssertDecl col:1
StaticAssertDecl col:1
```

#### 5.04 inside a struct; inside a function; at file scope with special characters in message
```c
struct S { int a; _Static_assert(sizeof(int) == 2, "in struct"); int b; };
void f(void) { _Static_assert(0, "in function"); }
_Static_assert(0, "tab\there \"quoted\" \x41 \n newline");
_Static_assert(0, L"wide");
_Static_assert(0, u8"utf8");
```
```
t.c:1:34: error: static assertion failed due to requirement 'sizeof(int) == 2': in struct  <err_static_assert_requirement_failed:Error>
t.c:1:46: note: expression evaluates to '4 == 2'  <note_expr_evaluates_to:Note>
t.c:2:31: error: static assertion failed: in function  <err_static_assert_failed:Error>
t.c:3:41: error: invalid escape sequence '\x41' in an unevaluated string literal  <err_unevaluated_string_invalid_escape_sequence:Error>
t.c:4:19: warning: encoding prefix 'L' on an unevaluated string literal has no effect [-Winvalid-unevaluated-string]  <warn_unevaluated_string_prefix:Warning>
      fix-it:{4:19-4:20}:""
t.c:4:16: error: static assertion failed: wide  <err_static_assert_failed:Error>
t.c:5:19: warning: encoding prefix 'u8' on an unevaluated string literal has no effect [-Winvalid-unevaluated-string]  <warn_unevaluated_string_prefix:Warning>
      fix-it:{5:19-5:21}:""
t.c:5:16: error: static assertion failed: utf8  <err_static_assert_failed:Error>
```
-pedantic: same.
AST:
```
RecordDecl col:8 struct S definition
  FieldDecl col:16 a 'int'
  StaticAssertDecl col:19
  FieldDecl col:70 b 'int'
FunctionDecl col:6 f 'void (void)'
StaticAssertDecl col:1
StaticAssertDecl col:1
```

#### 5.05 static_assert keyword (C11 without assert.h) and in C99 -pedantic
```c
static_assert(1, "x");
```
```
t.c:1:15: error: expected parameter declarator  <err_missing_param:Error>
t.c:1:15: error: expected ')'  <err_expected:Error>
t.c:1:14: note: to match this '('  <note_matching:Note>
t.c:1:1: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]  <ext_missing_type_specifier:ExtWarn>
      fix-it:{1:1-1:1}:"int"
```
-pedantic adds:
```
t.c:1:14: warning: a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]  <warn_strict_prototypes:Extension>
      fix-it:{1:21-1:21}:"void"
```
-pedantic-errors makes errors of: `1:14 a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]`
AST:
```
FunctionDecl col:1 static_assert 'int ()'
```

#### 5.06 _Static_assert in C99 -pedantic, missing parens, missing comma
```c
_Static_assert(1, "x");
```
flags: `-std=c99 -pedantic`
```
t.c:1:1: warning: '_Static_assert' is a C11 extension [-Wc11-extensions]  <ext_c11_feature:Extension>
```
-pedantic: same.
-pedantic-errors makes errors of: `1:1 '_Static_assert' is a C11 extension [-Wc11-extensions]`
AST:
```
StaticAssertDecl col:1
```

#### 5.07 _Static_assert syntax errors
```c
_Static_assert(1 "x");
_Static_assert 1, "x";
_Static_assert(1, "x")
int after;
```
```
t.c:1:17: error: expected ','  <err_expected:Error>
      fix-it:{1:17-1:17}:","
t.c:1:21: error: expected identifier or '('  <err_expected_either:Error>
t.c:2:16: error: expected '('  <err_expected:Error>
t.c:3:23: error: expected ';' after '_Static_assert'  <err_expected_semi_after_static_assert:Error>
      fix-it:{3:23-3:23}:";"
```
-pedantic: same.
AST:
```
StaticAssertDecl col:1
VarDecl col:5 after 'int'
```

## 6. Attributes, asm labels, __extension__

#### 6.01 unknown attribute; unknown attribute with args; misspelled known
```c
int a __attribute__((foo));
int b __attribute__((foo(1, 2)));
int c __attribute__((algned(8)));
int d __attribute__((__foo__));
```
```
t.c:1:22: warning: unknown attribute 'foo' ignored [-Wunknown-attributes]  <warn_unknown_attribute_ignored:Warning>
t.c:2:22: warning: unknown attribute 'foo' ignored [-Wunknown-attributes]  <warn_unknown_attribute_ignored:Warning>
t.c:3:22: warning: unknown attribute 'algned' ignored [-Wunknown-attributes]  <warn_unknown_attribute_ignored:Warning>
t.c:4:22: warning: unknown attribute '__foo__' ignored [-Wunknown-attributes]  <warn_unknown_attribute_ignored:Warning>
```
-pedantic: same.
AST:
```
VarDecl col:5 a 'int'
VarDecl col:5 b 'int'
VarDecl col:5 c 'int'
VarDecl col:5 d 'int'
```

#### 6.02 aligned: wrong argument count/type, not power of two, zero, huge, no argument
```c
int a __attribute__((aligned(1, 2)));
int b __attribute__((aligned("x")));
int c __attribute__((aligned(3)));
int d __attribute__((aligned(0)));
int e __attribute__((aligned));
int f __attribute__((aligned(1ULL << 40)));
int n;
int g __attribute__((aligned(n)));
int h __attribute__((aligned(1.0)));
```
```
t.c:1:22: error: 'aligned' attribute takes no more than 1 argument  <err_attribute_too_many_arguments:Error>
t.c:2:30: error: 'aligned' attribute requires integer constant  <err_aligned_attribute_argument_not_int:Error>
t.c:3:22: error: requested alignment is not a power of 2  <err_alignment_not_power_of_two:Error>
t.c:4:22: error: requested alignment is not a power of 2  <err_alignment_not_power_of_two:Error>
t.c:6:22: error: requested alignment must be 4294967296 bytes or smaller  <err_attribute_aligned_too_great:Error>
t.c:8:30: error: 'aligned' attribute requires integer constant  <err_aligned_attribute_argument_not_int:Error>
t.c:9:30: error: 'aligned' attribute requires integer constant  <err_aligned_attribute_argument_not_int:Error>
```
-pedantic: same.
AST:
```
VarDecl col:5 a 'int'
VarDecl col:5 b 'int'
VarDecl col:5 c 'int'
VarDecl col:5 d 'int'
VarDecl col:5 e 'int'
  AlignedAttr aligned
VarDecl col:5 f 'int'
VarDecl col:5 used n 'int'
VarDecl col:5 g 'int'
VarDecl col:5 h 'int'
```

#### 6.03 aligned less than natural (allowed on attribute, unlike _Alignas); on typedef, function, struct, field
```c
int a __attribute__((aligned(1)));
typedef int T __attribute__((aligned(2)));
void f(void) __attribute__((aligned(16)));
struct __attribute__((aligned(16))) S { char c; };
struct U { char c __attribute__((aligned(8))); };
```
```
(no diagnostics)
```
-pedantic: same.
AST:
```
VarDecl col:5 a 'int'
  AlignedAttr aligned
TypedefDecl col:13 T 'int'
  AlignedAttr aligned
FunctionDecl col:6 f 'void (void)'
  AlignedAttr aligned
RecordDecl col:37 struct S definition
  AlignedAttr aligned
  FieldDecl col:46 c 'char'
RecordDecl col:8 struct U definition
  FieldDecl col:17 c 'char'
```

#### 6.04 packed on a non-record, on a field, on a struct, on a variable, on a typedef
```c
int a __attribute__((packed));
struct S { char c; int i __attribute__((packed)); };
struct __attribute__((packed)) T { char c; int i; };
typedef int P __attribute__((packed));
void f(void) __attribute__((packed));
struct V { char c; int i; } __attribute__((packed(1)));
```
```
t.c:1:22: warning: 'packed' attribute ignored [-Wignored-attributes]  <warn_attribute_ignored:Warning>
t.c:4:30: warning: 'packed' attribute ignored [-Wignored-attributes]  <warn_attribute_ignored:Warning>
t.c:5:29: warning: 'packed' attribute ignored [-Wignored-attributes]  <warn_attribute_ignored:Warning>
t.c:6:44: error: 'packed' attribute takes no arguments  <err_attribute_wrong_number_arguments:Error>
```
-pedantic: same.
AST:
```
VarDecl col:5 a 'int'
RecordDecl col:8 struct S definition
  FieldDecl col:17 c 'char'
  FieldDecl col:24 i 'int'
RecordDecl col:32 struct T definition
  PackedAttr
  FieldDecl col:41 c 'char'
  FieldDecl col:48 i 'int'
TypedefDecl col:13 P 'int'
FunctionDecl col:6 f 'void (void)'
RecordDecl col:8 struct V definition
  FieldDecl col:17 c 'char'
  FieldDecl col:24 i 'int'
```

#### 6.05 mode: supported modes; invalid mode; mode on non-integer, on pointer
```c
typedef int qi __attribute__((mode(QI)));
typedef int hi __attribute__((mode(HI)));
typedef int si __attribute__((mode(SI)));
typedef int di __attribute__((mode(DI)));
typedef int ti __attribute__((mode(TI)));
typedef unsigned u8 __attribute__((mode(__QI__)));
typedef float sf __attribute__((mode(SF)));
typedef float df __attribute__((mode(DF)));
typedef int word __attribute__((mode(word)));
typedef int ptr __attribute__((mode(pointer)));
typedef int bad __attribute__((mode(XX)));
typedef int sfi __attribute__((mode(SF)));
typedef float qif __attribute__((mode(QI)));
typedef int *pm __attribute__((mode(DI)));
typedef int noarg __attribute__((mode));
typedef int strarg __attribute__((mode("SI")));
int v __attribute__((mode(HI)));
```
```
t.c:11:32: error: unknown machine mode 'XX'  <err_machine_mode:Error>
t.c:12:32: error: type of machine mode does not match type of base type  <err_mode_wrong_type:Error>
t.c:13:34: error: type of machine mode does not match type of base type  <err_mode_wrong_type:Error>
t.c:14:32: error: mode attribute only supported for integer and floating-point types  <err_mode_not_primitive:Error>
t.c:15:34: error: 'mode' attribute takes one argument  <err_attribute_wrong_number_arguments:Error>
t.c:16:35: error: 'mode' attribute requires an identifier  <err_attribute_argument_type:Error>
```
-pedantic: same.
AST:
```
TypedefDecl col:13 qi 'signed char'
  ModeAttr QI
TypedefDecl col:13 hi 'short'
  ModeAttr HI
TypedefDecl col:13 si 'int'
  ModeAttr SI
TypedefDecl col:13 di 'long'
  ModeAttr DI
TypedefDecl col:13 ti '__int128'
  ModeAttr TI
TypedefDecl col:18 u8 'unsigned char'
  ModeAttr __QI__
TypedefDecl col:15 sf 'float'
  ModeAttr SF
TypedefDecl col:15 df 'double'
  ModeAttr DF
TypedefDecl col:13 word 'long'
  ModeAttr word
TypedefDecl col:13 ptr 'long'
  ModeAttr pointer
TypedefDecl col:13 bad 'int'
TypedefDecl col:13 sfi 'float'
  ModeAttr SF
TypedefDecl col:15 qif 'unsigned char'
  ModeAttr QI
TypedefDecl col:14 pm 'unsigned long'
  ModeAttr DI
TypedefDecl col:13 noarg 'int'
TypedefDecl col:13 strarg 'int'
VarDecl col:5 v 'short'
  ModeAttr HI
```

#### 6.06 attributes in each GNU position
```c
__attribute__((unused)) int a1;
int __attribute__((unused)) a2;
int a3 __attribute__((unused));
int a4 __attribute__((unused)) = 1, a5 __attribute__((unused));
int * __attribute__((unused)) a6;
int (__attribute__((unused)) a7);
void f1(int p __attribute__((unused)));
void f2(__attribute__((unused)) int p);
void f3(void) __attribute__((noreturn));
__attribute__((noreturn)) void f4(void);
void __attribute__((noreturn)) f5(void);
struct __attribute__((packed)) S1 { int x; };
struct S2 { int x; } __attribute__((packed));
struct S3 { int x __attribute__((aligned(8))); };
enum __attribute__((packed)) E1 { A1 };
enum E2 { B1 __attribute__((deprecated)) , B2 };
int a8[3] __attribute__((aligned(16)));
typedef int T1 __attribute__((aligned(8)));
const __attribute__((unused)) int a9;
```
```
(no diagnostics)
```
-pedantic: same.
AST:
```
VarDecl col:29 a1 'int'
  UnusedAttr unused
VarDecl col:29 a2 'int'
  UnusedAttr unused
VarDecl col:5 a3 'int'
  UnusedAttr unused
VarDecl col:5 a4 'int' cinit
  UnusedAttr unused
VarDecl col:37 a5 'int'
  UnusedAttr unused
VarDecl col:31 a6 'int *'
  UnusedAttr unused
VarDecl col:30 a7 'int'
  UnusedAttr unused
FunctionDecl col:6 f1 'void (int)'
  ParmVarDecl col:13 p 'int'
FunctionDecl col:6 f2 'void (int)'
  ParmVarDecl col:37 p 'int'
FunctionDecl col:6 f3 'void (void) __attribute__((noreturn))'
FunctionDecl col:32 f4 'void (void) __attribute__((noreturn))'
FunctionDecl col:32 f5 'void (void) __attribute__((noreturn))'
RecordDecl col:32 struct S1 definition
  PackedAttr
  FieldDecl col:41 x 'int'
RecordDecl col:8 struct S2 definition
  PackedAttr
  FieldDecl col:17 x 'int'
RecordDecl col:8 struct S3 definition
  FieldDecl col:17 x 'int'
EnumDecl col:30 E1
  PackedAttr
  EnumConstantDecl col:35 A1 'int'
EnumDecl col:6 E2
  EnumConstantDecl col:11 B1 'int'
  EnumConstantDecl col:44 B2 'int'
VarDecl col:5 a8 'int[3]'
  AlignedAttr aligned
TypedefDecl col:13 T1 'int'
  AlignedAttr aligned
VarDecl col:35 a9 'const int'
  UnusedAttr unused
```

#### 6.07 __attribute__ on a function definition after the declarator
```c
void f(void) __attribute__((noinline)) { }
void g(void) __attribute__((unused)) __attribute__((cold)) { }
int h(a) __attribute__((unused)) int a; { return a; }
```
```
t.c:1:29: warning: GCC does not allow 'noinline' attribute in this position on a function definition [-Wgcc-compat]  <warn_attribute_on_function_definition:Warning>
t.c:2:29: warning: GCC does not allow 'unused' attribute in this position on a function definition [-Wgcc-compat]  <warn_attribute_on_function_definition:Warning>
t.c:2:53: warning: GCC does not allow 'cold' attribute in this position on a function definition [-Wgcc-compat]  <warn_attribute_on_function_definition:Warning>
t.c:3:25: warning: GCC does not allow 'unused' attribute in this position on a function definition [-Wgcc-compat]  <warn_attribute_on_function_definition:Warning>
t.c:3:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]  <warn_non_prototype_changes_behavior:Warning>
```
-pedantic: same.
AST:
```
FunctionDecl col:6 f 'void (void)'
  NoInlineAttr
FunctionDecl col:6 g 'void (void)'
  UnusedAttr unused
  ColdAttr
FunctionDecl col:5 h 'int (int)'
  ParmVarDecl col:38 used a 'int'
  UnusedAttr unused
```

#### 6.08 attribute syntax errors
```c
int a __attribute__((unused);
int b __attribute__(unused);
int c __attribute__((unused)) __attribute__;
int d __attribute__((aligned(8));
int e;
```
```
t.c:1:29: error: expected ')'  <err_expected:Error>
      fix-it:{1:29-1:29}:")"
t.c:2:21: error: expected '(' after '('  <err_expected_lparen_after:Error>
      fix-it:{2:21-2:21}:"("
t.c:3:44: error: expected '(' after 'attribute'  <err_expected_lparen_after:Error>
      fix-it:{3:44-3:44}:"("
t.c:4:33: error: expected ')'  <err_expected:Error>
      fix-it:{4:33-4:33}:")"
```
-pedantic: same.
AST:
```
VarDecl col:5 a 'int'
  UnusedAttr unused
VarDecl col:5 b 'int'
VarDecl col:5 c 'int'
  UnusedAttr unused
VarDecl col:5 d 'int'
  AlignedAttr aligned
VarDecl col:5 e 'int'
```

#### 6.09 attribute applies to wrong subject: noreturn on variable, unused fine, deprecated messages
```c
int v __attribute__((noreturn));
int w __attribute__((section(1)));
void f(void) __attribute__((format(printf, 1, 2)));
```
```
t.c:1:22: warning: 'noreturn' only applies to function types; type here is 'int' [-Wignored-attributes]  <warn_type_attribute_wrong_type:Warning>
t.c:2:30: error: expected string literal as argument of 'section' attribute  <err_expected_string_literal:Error>
t.c:3:29: error: 'format' attribute parameter 2 is out of bounds  <err_attribute_argument_out_of_bounds:Error>
```
-pedantic: same.
AST:
```
VarDecl col:5 v 'int'
VarDecl col:5 w 'int'
FunctionDecl col:6 f 'void (void)'
```

#### 6.10 asm labels on a function declaration, definition, object; conflicting asm labels on redeclarations
```c
int f(void) __asm__("ff");
int f(void) __asm__("gg");
int g(void) __asm("gg2");
int g(void) { return 0; }
int h(void) { return 0; }
int h(void) __asm__("hh");
extern int v __asm__("vv");
extern int v __asm__("ww");
int w __asm__("w2") __attribute__((unused)) = 1;
int x __attribute__((unused)) __asm__("x2");
```
```
t.c:2:5: error: conflicting asm label  <err_different_asm_label:Error>
t.c:1:21: note: previous declaration is here  <note_previous_declaration:Note>
t.c:6:21: warning: attribute declaration must precede definition [-Wignored-attributes]  <warn_attribute_precede_definition:Warning>
t.c:5:5: note: previous definition is here  <note_previous_definition:Note>
t.c:8:12: error: conflicting asm label  <err_different_asm_label:Error>
t.c:7:22: note: previous declaration is here  <note_previous_declaration:Note>
t.c:10:30: error: expected ';' after top level declarator  <err_invalid_token_after_toplevel_declarator:Error>
      fix-it:{10:30-10:30}:";"
```
-pedantic: same.
AST:
```
FunctionDecl col:5 f 'int (void)'
  AsmLabelAttr "ff" IsLiteralLabel
FunctionDecl prev col:5 f 'int (void)'
  AsmLabelAttr "gg" IsLiteralLabel
FunctionDecl col:5 g 'int (void)'
  AsmLabelAttr "gg2" IsLiteralLabel
FunctionDecl prev col:5 g 'int (void)'
  AsmLabelAttr Inherited "gg2" IsLiteralLabel
FunctionDecl col:5 h 'int (void)'
FunctionDecl prev col:5 h 'int (void)'
VarDecl col:12 v 'int' extern
  AsmLabelAttr "vv" IsLiteralLabel
VarDecl prev col:12 v 'int' extern
  AsmLabelAttr "ww" IsLiteralLabel
VarDecl col:5 w 'int' cinit
  UnusedAttr unused
  AsmLabelAttr "w2" IsLiteralLabel
VarDecl col:5 x 'int'
  UnusedAttr unused
```

#### 6.11 asm label syntax errors: non-string, wide string, missing paren
```c
int a __asm__(foo);
int b __asm__(L"x");
int c __asm__("c";
int d;
```
```
t.c:1:15: error: expected string literal in 'asm'  <err_expected_string_literal:Error>
t.c:2:19: error: cannot use wide string literal in 'asm'  <err_asm_operand_wide_string_literal:Error>
t.c:3:18: error: expected ')'  <err_expected:Error>
t.c:3:14: note: to match this '('  <note_matching:Note>
```
-pedantic adds:
```
t.c:1:19: warning: extra ';' outside of a function [-Wextra-semi]  <ext_extra_semi:Extension>
      fix-it:{1:19-1:20}:""
t.c:2:20: warning: extra ';' outside of a function [-Wextra-semi]  <ext_extra_semi:Extension>
      fix-it:{2:20-2:21}:""
```
-pedantic-errors makes errors of: `1:19 extra ';' outside of a function [-Wextra-semi]`; `2:20 extra ';' outside of a function [-Wextra-semi]`
AST:
```
EmptyDecl col:19
EmptyDecl col:20
VarDecl col:5 c 'int'
  AsmLabelAttr "c" IsLiteralLabel
VarDecl col:5 d 'int'
```

#### 6.12 asm label on a local variable / parameter / typedef
```c
void f(int p __asm__("p")) {}
typedef int T __asm__("T");
void g(void) { int l __asm__("l"); static int s __asm__("s"); register int r __asm__("eax"); }
```
```
t.c:1:14: error: expected ')'  <err_expected:Error>
t.c:1:7: note: to match this '('  <note_matching:Note>
t.c:3:30: warning: ignored asm label 'l' on automatic variable  <warn_asm_label_on_auto_decl:Warning>
```
-pedantic: same.
AST:
```
FunctionDecl col:6 f 'void (int)'
  ParmVarDecl col:12 p 'int'
TypedefDecl col:13 T 'int'
FunctionDecl col:6 g 'void (void)'
```

#### 6.13 __extension__ suppressing pedantic warnings
```c
__extension__ struct E {};
__extension__ int z[0];
__extension__ enum X { A = 0x80000000 };
__extension__ typedef _Complex int CI;
__extension__ long long ll;
struct S { __extension__ struct { int a; }; __extension__ int zz[0]; };
__extension__ enum F;
__extension__ union { int q; };
```
flags: `-std=c11`
```
t.c:8:15: warning: declaration does not declare anything [-Wmissing-declarations]  <ext_no_declarators:ExtWarn>
```
-pedantic: same.
-pedantic-errors makes errors of: `8:15 declaration does not declare anything [-Wmissing-declarations]`
AST:
```
RecordDecl col:22 struct E definition
VarDecl col:19 z 'int[0]'
EnumDecl col:20 X
  EnumConstantDecl col:24 A 'unsigned int'
TypedefDecl col:36 CI '_Complex int'
VarDecl col:25 ll 'long long'
RecordDecl col:8 struct S definition
  RecordDecl col:26 struct definition
  FieldDecl col:26 implicit 'struct S::(anonymous at t.c:6:26)'
  IndirectFieldDecl col:39 implicit a 'int'
  FieldDecl col:63 zz 'int[0]'
EnumDecl col:20 F
RecordDecl col:15 union definition
  FieldDecl col:27 q 'int'
```

#### 6.14 __extension__ does not suppress errors or non-pedantic warnings; nesting; in C89
```c
__extension__ long long a;
__extension__ _Bool b;
__extension__ int c[-1];
__extension__ __extension__ int d[0];
__extension__ signed signed int e;
__extension__ x;
```
flags: `-std=c89 -pedantic`
```
t.c:3:21: error: 'c' declared as an array with a negative size  <err_decl_negative_array_size:Error>
t.c:5:22: warning: duplicate 'signed' declaration specifier [-Wduplicate-decl-specifier]  <ext_warn_duplicate_declspec:ExtWarn>
      fix-it:{5:22-5:29}:""
```
-pedantic: same.
-pedantic-errors makes errors of: `5:22 duplicate 'signed' declaration specifier [-Wduplicate-decl-specifier]`
AST:
```
VarDecl col:25 a 'long long'
VarDecl col:21 b '_Bool'
VarDecl col:19 invalid c 'int'
VarDecl col:33 d 'int[0]'
VarDecl col:33 e 'int'
VarDecl col:15 x 'int'
```

#### 6.15 GNU alternative keywords; binary constant; typeof; alignof
```c
__inline void f(void);
__inline__ void g(void);
int *__restrict p;
int *__restrict__ q;
__const int c = 0;
__signed int s;
__signed__ int s2;
__volatile int v;
__volatile__ int v2;
__typeof__(c) t;
int al = __alignof__(double);
int b = 0b101;
typeof(c) t2;
int al2 = _Alignof(double);
int al3 = __alignof__ (struct { int x; });
```
```
t.c:13:11: error: expected function body after function declarator  <err_expected_fn_body:Error>
```
-pedantic adds:
```
t.c:12:9: warning: binary integer literals are a GNU extension [-Wgnu-binary-literal]  <ext_binary_literal:Extension>
```
-pedantic-errors makes errors of: `12:9 binary integer literals are a GNU extension [-Wgnu-binary-literal]`
AST:
```
FunctionDecl col:15 f 'void (void)' inline
FunctionDecl col:17 g 'void (void)' inline
VarDecl col:17 p 'int *restrict'
VarDecl col:19 q 'int *restrict'
VarDecl col:13 referenced c 'const int' cinit
VarDecl col:14 s 'int'
VarDecl col:16 s2 'int'
VarDecl col:16 v 'volatile int'
VarDecl col:18 v2 'volatile int'
VarDecl col:15 t 'typeof (c)':'const int'
VarDecl col:5 al 'int' cinit
VarDecl col:5 b 'int' cinit
VarDecl col:5 al2 'int' cinit
VarDecl col:5 al3 'int' cinit
RecordDecl col:24 struct definition
  FieldDecl col:37 x 'int'
```

#### 6.16 attribute on an empty declaration and on a declaration without declarator
```c
__attribute__((packed));
__attribute__((unused)) struct S { int x; };
struct T { int y; } __attribute__((unused));
```
```
t.c:2:16: warning: attribute 'unused' is ignored, place it after "struct" to apply attribute to type declaration [-Wignored-attributes]  <warn_declspec_attribute_ignored:Warning>
```
-pedantic adds:
```
t.c:1:24: warning: extra ';' outside of a function [-Wextra-semi]  <ext_extra_semi:Extension>
      fix-it:{1:24-1:25}:""
```
-pedantic-errors makes errors of: `1:24 extra ';' outside of a function [-Wextra-semi]`
AST:
```
EmptyDecl col:24
RecordDecl col:32 struct S definition
  FieldDecl col:40 x 'int'
RecordDecl col:8 struct T definition
  UnusedAttr unused
  FieldDecl col:16 y 'int'
```

#### 6.17 __int128 and builtin typedefs; __int128 in -pedantic
```c
__int128 a;
unsigned __int128 b;
__int128_t c;
__uint128_t d;
signed __int128 e;
long __int128 f;
```
```
t.c:6:1: error: 'long __int128' is invalid  <err_invalid_width_spec:Error>
```
-pedantic: same.
AST:
```
VarDecl col:10 a '__int128'
VarDecl col:19 b 'unsigned __int128'
VarDecl col:12 c '__int128_t':'__int128'
VarDecl col:13 d '__uint128_t':'unsigned __int128'
VarDecl col:17 e '__int128'
VarDecl col:15 f 'long'
```

#### 6.18 __extension__: which kinds it silences (Extension yes, ExtWarn no) in C11
```c
__extension__ struct F { int n; int f[]; };
__extension__ struct G { struct F f; int x; };
__extension__ struct H { int x; struct F f; };
__extension__ struct F arr[2];
__extension__ int bin = 0b101;
int bin2 = __extension__ 0b101;
__extension__ enum X;
__extension__ static int q[0];
__extension__ x;
__extension__ int y = { 1, };
```
```
t.c:2:35: warning: field 'f' with variable sized type 'struct F' not at the end of a struct or class is a GNU extension [-Wgnu-variable-sized-type-not-at-end]  <ext_variable_sized_type_in_struct:ExtWarn>
t.c:9:15: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]  <ext_missing_type_specifier:ExtWarn>
      fix-it:{9:15-9:15}:"int"
```
-pedantic: same.
-pedantic-errors makes errors of: `2:35 field 'f' with variable sized type 'struct F' not at the end of a struct or class is a GNU extension [-Wgnu-variable-sized-type-not-at-end]`
AST:
```
RecordDecl col:22 struct F definition
  FieldDecl col:30 n 'int'
  FieldDecl col:37 f 'int[]'
RecordDecl col:22 struct G definition
  FieldDecl col:35 f 'struct F'
  FieldDecl col:42 x 'int'
RecordDecl col:22 struct H definition
  FieldDecl col:30 x 'int'
  FieldDecl col:42 f 'struct F'
VarDecl col:24 arr 'struct F[2]'
VarDecl col:19 bin 'int' cinit
VarDecl col:5 bin2 'int' cinit
EnumDecl col:20 X
VarDecl col:26 q 'int[0]' static
VarDecl col:15 x 'int'
VarDecl col:19 y 'int' cinit
```

#### 6.19 __extension__ inside a struct member list and before a parameter / in expressions
```c
struct S { __extension__ int z[0]; int a; };
void f(__extension__ int z[0]);
int v = __extension__ (int)sizeof(int[0]);
```
```
t.c:2:8: error: expected parameter declarator  <err_missing_param:Error>
t.c:2:8: error: expected ')'  <err_expected:Error>
t.c:2:7: note: to match this '('  <note_matching:Note>
```
-pedantic adds:
```
t.c:2:7: warning: a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]  <warn_strict_prototypes:Extension>
      fix-it:{2:30-2:30}:"void"
```
-pedantic-errors makes errors of: `2:7 a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]`
AST:
```
RecordDecl col:8 struct S definition
  FieldDecl col:30 z 'int[0]'
  FieldDecl col:40 a 'int'
FunctionDecl col:6 f 'void ()'
VarDecl col:5 v 'int' cinit
```

## 7. Syntax errors and recovery

#### 7.01 missing ';' after a struct definition followed by a declaration / by a function
```c
struct S { int a; }
int x;
struct T { int b; }
void f(void);
struct U { int c; }
struct V { int d; };
```
```
t.c:1:20: error: expected ';' after struct  <err_expected_after:Error>
      fix-it:{1:20-1:20}:";"
t.c:3:20: error: expected ';' after struct  <err_expected_after:Error>
      fix-it:{3:20-3:20}:";"
t.c:5:20: error: expected ';' after struct  <err_expected_after:Error>
      fix-it:{5:20-5:20}:";"
```
-pedantic: same.
AST:
```
RecordDecl col:8 struct S definition
  FieldDecl col:16 a 'int'
VarDecl col:5 x 'int'
RecordDecl col:8 struct T definition
  FieldDecl col:16 b 'int'
FunctionDecl col:6 f 'void (void)'
RecordDecl col:8 struct U definition
  FieldDecl col:16 c 'int'
RecordDecl col:8 struct V definition
  FieldDecl col:16 d 'int'
```

#### 7.02 missing ';' after a struct definition at end of file
```c
struct S { int a; }
```
```
t.c:1:20: error: expected ';' after struct  <err_expected_after:Error>
      fix-it:{1:20-1:20}:";"
```
-pedantic: same.
AST:
```
RecordDecl col:8 struct S definition
  FieldDecl col:16 a 'int'
```

#### 7.03 missing ';' after a declaration (next line starts a new declaration)
```c
int a
int b;
int c = 1
int d;
int e, f
static int g;
```
```
t.c:1:6: error: expected ';' after top level declarator  <err_invalid_token_after_toplevel_declarator:Error>
      fix-it:{1:6-1:6}:";"
t.c:3:10: error: expected ';' after top level declarator  <err_invalid_token_after_toplevel_declarator:Error>
      fix-it:{3:10-3:10}:";"
t.c:5:9: error: expected ';' after top level declarator  <err_invalid_token_after_toplevel_declarator:Error>
      fix-it:{5:9-5:9}:";"
```
-pedantic: same.
AST:
```
VarDecl col:5 a 'int'
VarDecl col:5 b 'int'
VarDecl col:5 c 'int' cinit
VarDecl col:5 d 'int'
VarDecl col:5 e 'int'
VarDecl col:8 f 'int'
VarDecl col:12 g 'int' static
```

#### 7.04 missing ';' after a function declaration; after typedef; before '}' in struct
```c
void f(void)
void g(void);
typedef int T
T t;
struct S { int a; int b };
```
```
t.c:1:13: error: expected ';' after top level declarator  <err_invalid_token_after_toplevel_declarator:Error>
      fix-it:{1:13-1:13}:";"
t.c:3:14: error: expected ';' after top level declarator  <err_invalid_token_after_toplevel_declarator:Error>
      fix-it:{3:14-3:14}:";"
t.c:5:24: warning: expected ';' at end of declaration list  <ext_expected_semi_decl_list:ExtWarn>
      fix-it:{5:24-5:24}:";"
```
-pedantic: same.
AST:
```
FunctionDecl col:6 f 'void (void)'
FunctionDecl col:6 g 'void (void)'
TypedefDecl col:13 referenced T 'int'
VarDecl col:3 t 'T':'int'
RecordDecl col:8 struct S definition
  FieldDecl col:16 a 'int'
  FieldDecl col:23 b 'int'
```

#### 7.05 missing ';' after declaration with identifier on next line; mid-line garbage
```c
int a b;
int c 5;
int d = 1 2;
int e;
```
```
t.c:1:6: error: expected ';' after top level declarator  <err_invalid_token_after_toplevel_declarator:Error>
      fix-it:{1:6-1:6}:";"
t.c:2:6: error: expected ';' after top level declarator  <err_invalid_token_after_toplevel_declarator:Error>
      fix-it:{2:6-2:6}:";"
t.c:3:10: error: expected ';' after top level declarator  <err_invalid_token_after_toplevel_declarator:Error>
      fix-it:{3:10-3:10}:";"
```
-pedantic: same.
AST:
```
VarDecl col:5 a 'int'
VarDecl col:5 c 'int'
VarDecl col:5 d 'int' cinit
VarDecl col:5 e 'int'
```

#### 7.06 unexpected token at file scope
```c
+;
int a;
);
int b;
5 x;
int c;
```
```
t.c:1:1: error: expected external declaration  <err_expected_external_declaration:Error>
t.c:3:1: error: expected identifier or '('  <err_expected_either:Error>
t.c:5:1: error: expected identifier or '('  <err_expected_either:Error>
```
-pedantic adds:
```
t.c:1:2: warning: extra ';' outside of a function [-Wextra-semi]  <ext_extra_semi:Extension>
      fix-it:{1:2-1:3}:""
```
-pedantic-errors makes errors of: `1:2 extra ';' outside of a function [-Wextra-semi]`
AST:
```
EmptyDecl col:2
VarDecl col:5 a 'int'
VarDecl col:5 b 'int'
VarDecl col:5 c 'int'
```

#### 7.07 unexpected keywords at file scope
```c
return 0;
int a;
if (1) {}
int b;
else;
int c;
```
```
t.c:1:1: error: expected identifier or '('  <err_expected_either:Error>
t.c:3:1: error: expected identifier or '('  <err_expected_either:Error>
t.c:5:1: error: expected identifier or '('  <err_expected_either:Error>
```
-pedantic: same.
AST:
```
VarDecl col:5 a 'int'
VarDecl col:5 b 'int'
VarDecl col:5 c 'int'
```

#### 7.08 unbalanced ')' in a declaration
```c
int (a));
int b;
int f(int));
int c;
int g(int x;
int d;
```
```
t.c:1:8: error: extraneous ')' before ';'  <err_extraneous_token_before_semi:Error>
      fix-it:{1:8-1:9}:""
t.c:3:11: error: expected function body after function declarator  <err_expected_fn_body:Error>
t.c:5:12: error: expected ')'  <err_expected:Error>
t.c:5:6: note: to match this '('  <note_matching:Note>
```
-pedantic: same.
AST:
```
VarDecl col:6 a 'int'
VarDecl col:5 b 'int'
VarDecl col:5 c 'int'
FunctionDecl col:5 g 'int (int)'
  ParmVarDecl col:11 x 'int'
VarDecl col:5 d 'int'
```

#### 7.09 unbalanced ']' in a declaration
```c
int a[3]];
int b;
int c[3;
int d;
int e[3 int f;
int g;
```
```
t.c:1:9: error: extraneous ']' before ';'  <err_extraneous_token_before_semi:Error>
      fix-it:{1:9-1:10}:""
t.c:3:8: error: expected ']'  <err_expected:Error>
t.c:3:6: note: to match this '['  <note_matching:Note>
t.c:5:9: error: expected ']'  <err_expected:Error>
t.c:5:6: note: to match this '['  <note_matching:Note>
```
-pedantic: same.
AST:
```
VarDecl col:5 a 'int[3]'
VarDecl col:5 b 'int'
VarDecl col:5 d 'int'
VarDecl col:5 g 'int'
```

#### 7.10 stray '}' at file scope (extraneous closing brace)
```c
int a;
}
int b;
}}
int c;
```
```
t.c:2:1: error: extraneous closing brace ('}')  <err_extraneous_closing_brace:Error>
t.c:4:1: error: extraneous closing brace ('}')  <err_extraneous_closing_brace:Error>
t.c:4:2: error: extraneous closing brace ('}')  <err_extraneous_closing_brace:Error>
```
-pedantic: same.
AST:
```
VarDecl col:5 a 'int'
VarDecl col:5 b 'int'
VarDecl col:5 c 'int'
```

#### 7.11 garbage inside a struct body
```c
struct S { int a; 5; int b; };
struct T { int c; + d; int e; };
struct U { int f; int g h; int i; };
struct V { int j; int; int k; };
int after;
```
```
t.c:1:19: error: type name requires a specifier or qualifier  <err_typename_requires_specqual:Error>
t.c:1:19: error: expected member name or ';' after declaration specifiers  <err_expected_member_name_or_semi:Error>
t.c:1:18: error: expected ';' at end of declaration list  <err_expected_semi_decl_list:Error>
      fix-it:{1:18-1:18}:";"
t.c:2:19: error: type name requires a specifier or qualifier  <err_typename_requires_specqual:Error>
t.c:2:19: error: expected member name or ';' after declaration specifiers  <err_expected_member_name_or_semi:Error>
t.c:2:18: error: expected ';' at end of declaration list  <err_expected_semi_decl_list:Error>
      fix-it:{2:18-2:18}:";"
t.c:3:24: error: expected ';' at end of declaration list  <err_expected_semi_decl_list:Error>
      fix-it:{3:24-3:24}:";"
t.c:4:19: warning: declaration does not declare anything [-Wmissing-declarations]  <ext_no_declarators:ExtWarn>
```
-pedantic: same.
-pedantic-errors makes errors of: `4:19 declaration does not declare anything [-Wmissing-declarations]`
AST:
```
RecordDecl col:8 invalid struct S definition
  FieldDecl col:16 a 'int'
  FieldDecl> col:19 invalid 'int'
  FieldDecl col:26 b 'int'
RecordDecl col:8 invalid struct T definition
  FieldDecl col:16 c 'int'
  FieldDecl> col:19 invalid 'int'
  FieldDecl col:28 e 'int'
RecordDecl col:8 struct U definition
  FieldDecl col:16 f 'int'
  FieldDecl col:23 g 'int'
  FieldDecl col:32 i 'int'
RecordDecl col:8 struct V definition
  FieldDecl col:16 j 'int'
  FieldDecl col:28 k 'int'
VarDecl col:5 after 'int'
```

#### 7.12 garbage inside a struct body: unknown type names, missing ';' before next member
```c
struct S { foo a; int b; };
struct T { int a int b; };
struct U { int a, ; int b; };
int after;
```
```
t.c:1:12: error: unknown type name 'foo'  <err_unknown_typename:Error>
t.c:2:17: error: expected ';' at end of declaration list  <err_expected_semi_decl_list:Error>
      fix-it:{2:17-2:17}:";"
t.c:3:19: error: expected member name or ';' after declaration specifiers  <err_expected_member_name_or_semi:Error>
```
-pedantic: same.
AST:
```
RecordDecl col:8 invalid struct S definition
  FieldDecl col:16 invalid a 'int'
  FieldDecl col:23 b 'int'
RecordDecl col:8 struct T definition
  FieldDecl col:16 a 'int'
RecordDecl col:8 invalid struct U definition
  FieldDecl col:16 a 'int'
  FieldDecl col:12 invalid 'int'
  FieldDecl col:25 b 'int'
VarDecl col:5 after 'int'
```

#### 7.13 function definition whose body has unbalanced braces at end of file
```c
int f(void) {
  if (1) {
    return 0;
}
```
```
t.c:4:2: error: expected '}'  <err_expected:Error>
t.c:1:13: note: to match this '{'  <note_matching:Note>
```
-pedantic: same.
AST:
```
FunctionDecl line:1:5 f 'int (void)'
```

#### 7.14 struct body not closed at end of file
```c
struct S {
  int a;
```
```
t.c:2:9: error: expected '}'  <err_expected:Error>
t.c:1:10: note: to match this '{'  <note_matching:Note>
t.c:2:9: error: expected ';' after struct  <err_expected_after:Error>
      fix-it:{2:9-2:9}:";"
```
-pedantic: same.
AST:
```
RecordDecl col:8 struct S definition
  FieldDecl col:7 a 'int'
```

#### 7.15 parameter list problems
```c
void f(int a, );
void g(, int a);
void h(int a b);
void k(int a,, int b);
void m(...);
void n(int, ...,);
int after;
```
```
t.c:1:15: error: expected parameter declarator  <err_missing_param:Error>
t.c:2:8: error: expected parameter declarator  <err_missing_param:Error>
t.c:3:14: error: expected ')'  <err_expected:Error>
t.c:3:7: note: to match this '('  <note_matching:Note>
t.c:4:14: error: expected parameter declarator  <err_missing_param:Error>
t.c:5:8: error: ISO C requires a named parameter before '...'  <err_ellipsis_first_param:Error>
t.c:6:16: error: expected ')'  <err_expected:Error>
t.c:6:7: note: to match this '('  <note_matching:Note>
```
-pedantic: same.
AST:
```
FunctionDecl col:6 f 'void (int)'
  ParmVarDecl col:12 a 'int'
FunctionDecl col:6 g 'void (int)'
  ParmVarDecl col:14 a 'int'
FunctionDecl col:6 h 'void (int)'
  ParmVarDecl col:12 a 'int'
FunctionDecl col:6 k 'void (int, int)'
  ParmVarDecl col:12 a 'int'
  ParmVarDecl col:20 b 'int'
FunctionDecl col:6 m 'void (...)'
FunctionDecl col:6 n 'void (int, ...)'
  ParmVarDecl col:11 'int'
VarDecl col:5 after 'int'
```

#### 7.16 'expected ';' after top level declarator' variants
```c
int a = 1 int b = 2;
int c int d;
int (*e)(void) int f;
int after;
```
```
t.c:1:10: error: expected ';' after top level declarator  <err_invalid_token_after_toplevel_declarator:Error>
      fix-it:{1:10-1:10}:";"
t.c:2:6: error: expected ';' after top level declarator  <err_invalid_token_after_toplevel_declarator:Error>
      fix-it:{2:6-2:6}:";"
t.c:3:15: error: expected ';' after top level declarator  <err_invalid_token_after_toplevel_declarator:Error>
      fix-it:{3:15-3:15}:";"
```
-pedantic: same.
AST:
```
VarDecl col:5 a 'int' cinit
VarDecl col:15 b 'int' cinit
VarDecl col:5 c 'int'
VarDecl col:11 d 'int'
VarDecl col:7 e 'int (*)(void)'
VarDecl col:20 f 'int'
VarDecl col:5 after 'int'
```

#### 7.17 expected parameter declarator
```c
void f(1);
void g(int, 2);
void h("x");
int after;
```
```
t.c:1:8: error: expected parameter declarator  <err_missing_param:Error>
t.c:1:8: error: expected ')'  <err_expected:Error>
t.c:1:7: note: to match this '('  <note_matching:Note>
t.c:2:13: error: expected parameter declarator  <err_missing_param:Error>
t.c:2:13: error: expected ')'  <err_expected:Error>
t.c:2:7: note: to match this '('  <note_matching:Note>
t.c:3:8: error: expected parameter declarator  <err_missing_param:Error>
t.c:3:8: error: expected ')'  <err_expected:Error>
t.c:3:7: note: to match this '('  <note_matching:Note>
```
-pedantic adds:
```
t.c:1:7: warning: a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]  <warn_strict_prototypes:Extension>
      fix-it:{1:9-1:9}:"void"
t.c:3:7: warning: a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]  <warn_strict_prototypes:Extension>
      fix-it:{3:11-3:11}:"void"
```
-pedantic-errors makes errors of: `1:7 a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]`; `3:7 a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]`
AST:
```
FunctionDecl col:6 f 'void ()'
FunctionDecl col:6 g 'void (int)'
  ParmVarDecl col:11 'int'
FunctionDecl col:6 h 'void ()'
VarDecl col:5 after 'int'
```

#### 7.18 extraneous ')' before ';'
```c
int a);
int f(void));
int b;
```
```
t.c:1:6: error: extraneous ')' before ';'  <err_extraneous_token_before_semi:Error>
      fix-it:{1:6-1:7}:""
t.c:2:12: error: expected function body after function declarator  <err_expected_fn_body:Error>
```
-pedantic: same.
AST:
```
VarDecl col:5 a 'int'
VarDecl col:5 b 'int'
```

#### 7.19 extraneous closing brace in middle; '{' at file scope
```c
{ int a; }
int b;
```
```
t.c:1:1: error: expected identifier or '('  <err_expected_either:Error>
```
-pedantic: same.
AST:
```
VarDecl col:5 b 'int'
```

#### 7.20 two or three consecutive errors in one file (recovery)
```c
int a = ;
int b = 1 +;
int c = (1;
int d;
struct S { int x } s;
struct T { int y; } t
int e;
```
```
t.c:1:9: error: expected expression  <err_expected_expression:Error>
t.c:2:12: error: expected expression  <err_expected_expression:Error>
t.c:3:11: error: expected ')'  <err_expected:Error>
t.c:3:9: note: to match this '('  <note_matching:Note>
t.c:5:17: warning: expected ';' at end of declaration list  <ext_expected_semi_decl_list:ExtWarn>
      fix-it:{5:17-5:17}:";"
t.c:6:22: error: expected ';' after top level declarator  <err_invalid_token_after_toplevel_declarator:Error>
      fix-it:{6:22-6:22}:";"
```
-pedantic: same.
AST:
```
VarDecl col:5 a 'int'
VarDecl col:5 b 'int'
VarDecl col:5 c 'int' cinit
VarDecl col:5 d 'int'
RecordDecl col:8 struct S definition
  FieldDecl col:16 x 'int'
VarDecl col:20 s 'struct S'
RecordDecl col:8 struct T definition
  FieldDecl col:16 y 'int'
VarDecl col:21 t 'struct T'
VarDecl col:5 e 'int'
```

#### 7.21 error inside an initializer; garbage in brace initializer
```c
int a[] = { 1, 2, + };
int b[] = { 1 2 };
int c = { 1, };
int d[2] = { [5] = 1 };
int e;
```
```
t.c:1:21: error: expected expression  <err_expected_expression:Error>
t.c:2:15: error: expected '}'  <err_expected:Error>
t.c:2:11: note: to match this '{'  <note_matching:Note>
t.c:4:15: error: array designator index (5) exceeds array bounds (2)  <err_array_designator_too_large:Error>
```
-pedantic: same.
AST:
```
VarDecl col:5 a 'int[]'
VarDecl col:5 b 'int[]'
VarDecl col:5 c 'int' cinit
VarDecl col:5 d 'int[2]' cinit
VarDecl col:5 e 'int'
```

#### 7.22 missing type entirely before declarator list, misuse of comma
```c
int a,;
int , b;
,int c;
int d;
```
```
t.c:1:7: error: expected identifier or '('  <err_expected_either:Error>
t.c:2:5: error: expected identifier or '('  <err_expected_either:Error>
t.c:3:1: error: expected identifier or '('  <err_expected_either:Error>
```
-pedantic: same.
AST:
```
VarDecl col:5 a 'int'
VarDecl col:5 d 'int'
```

#### 7.23 enum body errors
```c
enum E { A, B C, D };
enum F { 1, G };
enum H { I = , J };
enum K { L M };
int after;
```
```
t.c:1:14: error: missing ',' between enumerators  <err_enumerator_list_missing_comma:Error>
      fix-it:{1:14-1:14}:", "
t.c:2:10: error: expected identifier  <err_expected_unqualified_id:Error>
t.c:3:14: error: expected expression  <err_expected_expression:Error>
t.c:4:11: error: missing ',' between enumerators  <err_enumerator_list_missing_comma:Error>
      fix-it:{4:11-4:11}:", "
```
-pedantic: same.
AST:
```
EnumDecl col:6 E
  EnumConstantDecl col:10 A 'int'
  EnumConstantDecl col:13 B 'int'
  EnumConstantDecl col:15 C 'int'
  EnumConstantDecl col:18 D 'int'
EnumDecl col:6 F
  EnumConstantDecl col:13 G 'int'
EnumDecl col:6 H
  EnumConstantDecl col:10 I 'int'
  EnumConstantDecl col:16 J 'int'
EnumDecl col:6 K
  EnumConstantDecl col:10 L 'int'
  EnumConstantDecl col:12 M 'int'
VarDecl col:5 after 'int'
```

#### 7.24 errors in declaration specifiers: unknown type name recovery as identifier
```c
foo bar;
foo bar baz;
foo *p, q;
unsigned foo x;
int after;
```
```
t.c:1:1: error: unknown type name 'foo'  <err_unknown_typename:Error>
t.c:2:1: error: unknown type name 'foo'  <err_unknown_typename:Error>
t.c:2:8: error: expected ';' after top level declarator  <err_invalid_token_after_toplevel_declarator:Error>
      fix-it:{2:8-2:8}:";"
t.c:3:1: error: unknown type name 'foo'  <err_unknown_typename:Error>
t.c:4:13: error: expected ';' after top level declarator  <err_invalid_token_after_toplevel_declarator:Error>
      fix-it:{4:13-4:13}:";"
```
-pedantic: same.
AST:
```
VarDecl col:5 invalid bar 'int'
VarDecl col:5 invalid bar 'int'
VarDecl col:6 invalid p 'int *'
VarDecl col:10 foo 'unsigned int'
VarDecl col:5 after 'int'
```

#### 7.25 missing closing ')' in function declarator at end of line; missing '(' etc
```c
void f(int a
int b;
void g int c;
int after;
```
```
t.c:2:1: error: expected ')'  <err_expected:Error>
t.c:1:7: note: to match this '('  <note_matching:Note>
t.c:3:6: error: variable has incomplete type 'void'  <err_typecheck_decl_incomplete_type:Error>
t.c:3:7: error: expected ';' after top level declarator  <err_invalid_token_after_toplevel_declarator:Error>
      fix-it:{3:7-3:7}:";"
```
-pedantic: same.
AST:
```
FunctionDecl col:6 f 'void (int)'
  ParmVarDecl col:12 a 'int'
VarDecl col:6 invalid g 'void'
VarDecl col:12 c 'int'
VarDecl col:5 after 'int'
```

#### 7.26 typo in keyword (stuct)
```c
stuct S { int a; };
int after;
```
```
t.c:1:1: error: unknown type name 'stuct'; did you mean 'struct'?  <err_unknown_type_or_class_name_suggest:Error,err_unknown_typename_suggest:Error>
      fix-it:{1:1-1:6}:"struct"
```
-pedantic: same.
AST:
```
RecordDecl col:7 struct S definition
  FieldDecl col:15 a 'int'
VarDecl col:5 after 'int'
```

#### 7.27 function definition with missing '{' (statement-like body) and K&R ambiguities
```c
int f(void) return 0;
int g(void);
int h(void) int a; { return 0; }
int after;
```
```
t.c:1:13: error: expected function body after function declarator  <err_expected_fn_body:Error>
t.c:3:12: error: expected ';' after top level declarator  <err_invalid_token_after_toplevel_declarator:Error>
      fix-it:{3:12-3:12}:";"
t.c:3:20: error: expected identifier or '('  <err_expected_either:Error>
```
-pedantic: same.
AST:
```
FunctionDecl col:5 g 'int (void)'
FunctionDecl col:5 h 'int (void)'
VarDecl col:17 a 'int'
VarDecl col:5 after 'int'
```

#### 7.28 extra ')' / '}' within struct
```c
struct S { int a); int b; };
struct T { int c; } };
int after;
```
```
t.c:1:17: error: expected ';' at end of declaration list  <err_expected_semi_decl_list:Error>
      fix-it:{1:17-1:17}:";"
t.c:2:21: error: expected identifier or '('  <err_expected_either:Error>
t.c:2:21: error: extraneous closing brace ('}')  <err_extraneous_closing_brace:Error>
```
-pedantic adds:
```
t.c:2:22: warning: extra ';' outside of a function [-Wextra-semi]  <ext_extra_semi:Extension>
      fix-it:{2:22-2:23}:""
```
-pedantic-errors makes errors of: `2:22 extra ';' outside of a function [-Wextra-semi]`
AST:
```
RecordDecl col:8 struct S definition
  FieldDecl col:16 a 'int'
  FieldDecl col:24 b 'int'
RecordDecl col:8 struct T definition
  FieldDecl col:16 c 'int'
EmptyDecl col:22
VarDecl col:5 after 'int'
```

#### 7.29 'expected external declaration' skips only the bad token
```c
+ 1 2 3; int a;
- x;
int b;
```
```
t.c:1:1: error: expected external declaration  <err_expected_external_declaration:Error>
t.c:1:3: error: expected identifier or '('  <err_expected_either:Error>
t.c:2:1: error: expected external declaration  <err_expected_external_declaration:Error>
t.c:2:3: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]  <ext_missing_type_specifier:ExtWarn>
      fix-it:{2:3-2:3}:"int"
```
-pedantic: same.
AST:
```
VarDecl col:14 a 'int'
VarDecl col:3 x 'int'
VarDecl col:5 b 'int'
```

#### 7.30 enum missing ';' before declaration; union
```c
enum E { A } int x;
enum F { B }
int y;
union U { int a; }
int z;
```
```
t.c:1:13: error: expected ';' after enum  <err_expected_after:Error>
      fix-it:{1:13-1:13}:";"
t.c:2:13: error: expected ';' after enum  <err_expected_after:Error>
      fix-it:{2:13-2:13}:";"
t.c:4:19: error: expected ';' after union  <err_expected_after:Error>
      fix-it:{4:19-4:19}:";"
```
-pedantic: same.
AST:
```
EnumDecl col:6 E
  EnumConstantDecl col:10 A 'int'
VarDecl col:18 x 'int'
EnumDecl col:6 F
  EnumConstantDecl col:10 B 'int'
VarDecl col:5 y 'int'
RecordDecl col:7 union U definition
  FieldDecl col:15 a 'int'
VarDecl col:5 z 'int'
```

#### 7.31 struct definition followed by identifier on the next line (taken as declarator)
```c
struct S { int a; }
x;
struct T { int b; }
foo y;
```
```
t.c:3:20: error: expected ';' after struct  <err_expected_after:Error>
t.c:4:1: error: unknown type name 'foo'  <err_unknown_typename:Error>
```
-pedantic: same.
AST:
```
RecordDecl col:8 struct S definition
  FieldDecl col:16 a 'int'
VarDecl col:1 x 'struct S'
RecordDecl col:8 struct T definition
  FieldDecl col:16 b 'int'
VarDecl col:5 invalid y 'int'
```

#### 7.32 comma at end of line where ';' was meant
```c
int a,
int b;
int c, d,
struct S { int x; } s;
```
```
t.c:1:6: error: expected ';' at end of declaration  <err_expected_semi_declaration:Error>
      fix-it:{1:6-1:7}:";"
t.c:3:9: error: expected ';' at end of declaration  <err_expected_semi_declaration:Error>
      fix-it:{3:9-3:10}:";"
```
-pedantic: same.
AST:
```
VarDecl col:5 a 'int'
VarDecl col:5 b 'int'
VarDecl col:5 c 'int'
VarDecl col:8 d 'int'
RecordDecl col:8 struct S definition
  FieldDecl col:16 x 'int'
VarDecl col:21 s 'struct S'
```

#### 7.33 ':' or ',' typo for ';' (IsCommonTypo)
```c
int a:
int b;
int c = 1,
int d;
```
```
t.c:1:6: error: expected ';' after top level declarator  <err_invalid_token_after_toplevel_declarator:Error>
      fix-it:{1:6-1:7}:";"
t.c:3:10: error: expected ';' at end of declaration  <err_expected_semi_declaration:Error>
      fix-it:{3:10-3:11}:";"
```
-pedantic: same.
AST:
```
VarDecl col:5 a 'int'
VarDecl col:5 b 'int'
VarDecl col:5 c 'int' cinit
VarDecl col:5 d 'int'
```

#### 7.34 garbage between declarations with braces: skipped as a unit
```c
int a = 1 { 2 } int b;
int c;
int d [ 1 2 ] int e;
int f;
```
```
t.c:1:10: error: expected ';' after top level declarator  <err_invalid_token_after_toplevel_declarator:Error>
      fix-it:{1:10-1:10}:";"
t.c:3:11: error: expected ']'  <err_expected:Error>
t.c:3:7: note: to match this '['  <note_matching:Note>
t.c:3:14: error: expected ';' after top level declarator  <err_invalid_token_after_toplevel_declarator:Error>
      fix-it:{3:14-3:14}:";"
```
-pedantic: same.
AST:
```
VarDecl col:5 a 'int' cinit
VarDecl col:21 b 'int'
VarDecl col:5 c 'int'
VarDecl col:5 d 'int[1]'
VarDecl col:19 e 'int'
VarDecl col:5 f 'int'
```

#### 7.35 invalid declarator: skips to ';' (SkipMalformedDecl), skipping balanced brackets
```c
int (;
int g;
int * 3 { ; } ;
int h;
int ( { ; } ) ;
int i;
```
```
t.c:1:6: error: expected identifier or '('  <err_expected_either:Error>
t.c:1:6: error: expected ')'  <err_expected:Error>
t.c:1:5: note: to match this '('  <note_matching:Note>
t.c:3:7: error: expected identifier or '('  <err_expected_either:Error>
t.c:5:7: error: expected identifier or '('  <err_expected_either:Error>
t.c:5:7: error: expected ')'  <err_expected:Error>
t.c:5:5: note: to match this '('  <note_matching:Note>
```
-pedantic: same.
AST:
```
VarDecl col:5 g 'int'
VarDecl col:5 h 'int'
VarDecl col:5 i 'int'
```

#### 7.36 function body: errors inside a body do not escape (body parsed, stage 2) - simple
```c
int f(void) { int x = ; return 0; }
int g(void) { +; }
int after;
```
```
t.c:1:23: error: expected expression  <err_expected_expression:Error>
t.c:2:16: error: expected expression  <err_expected_expression:Error>
```
-pedantic: same.
AST:
```
FunctionDecl col:5 f 'int (void)'
FunctionDecl col:5 g 'int (void)'
VarDecl col:5 after 'int'
```

#### 7.37 nested unmatched '(' in parameter list followed by a new line declaration
```c
void f(int (*p)(int);
int g;
void h(int a[3);
int k;
```
```
t.c:1:21: error: expected ')'  <err_expected:Error>
t.c:1:7: note: to match this '('  <note_matching:Note>
t.c:3:15: error: expected ']'  <err_expected:Error>
t.c:3:13: note: to match this '['  <note_matching:Note>
```
-pedantic: same.
AST:
```
FunctionDecl col:6 f 'void (int (*)(int))'
  ParmVarDecl col:14 p 'int (*)(int)'
VarDecl col:5 g 'int'
FunctionDecl col:6 h 'void (int *)'
  ParmVarDecl> col:12 a 'int *'
VarDecl col:5 k 'int'
```

#### 7.38 missing ')' in function declarator before '{'
```c
int f(int a { return a; }
int after;
```
```
t.c:1:13: error: expected ')'  <err_expected:Error>
t.c:1:6: note: to match this '('  <note_matching:Note>
```
-pedantic: same.
AST:
```
FunctionDecl col:5 f 'int (int)'
  ParmVarDecl col:11 a 'int'
```

#### 7.39 _Noreturn misplaced after declarator; inline misplaced
```c
void f(void) _Noreturn;
void g(void) inline;
```
```
t.c:1:14: error: '_Noreturn' keyword must precede function declarator  <err_c11_noreturn_misplaced:Error>
      fix-it:{1:1-1:1}:"_Noreturn "
      fix-it:{1:14-1:23}:""
t.c:2:13: error: expected ';' after top level declarator  <err_invalid_token_after_toplevel_declarator:Error>
      fix-it:{2:13-2:13}:";"
t.c:2:14: error: 'inline' can only appear on functions  <err_inline_non_function:Error>
t.c:2:14: warning: declaration does not declare anything [-Wmissing-declarations]  <ext_no_declarators:ExtWarn>
```
-pedantic: same.
-pedantic-errors makes errors of: `2:14 declaration does not declare anything [-Wmissing-declarations]`
AST:
```
FunctionDecl col:6 f 'void (void)'
  C11NoReturnAttr
FunctionDecl col:6 g 'void (void)'
```

#### 7.40 typedef name used as declarator name in same scope after error
```c
typedef int T;
T T;
int T2;
```
```
t.c:2:3: error: redefinition of 'T' as different kind of symbol  <err_redefinition_different_kind:Error>
t.c:1:13: note: previous definition is here  <note_previous_definition:Note>
```
-pedantic: same.
AST:
```
TypedefDecl col:13 referenced T 'int'
VarDecl col:3 invalid T 'T':'int'
VarDecl col:5 T2 'int'
```

#### 7.41 missing declarator after type in struct, bit-field without declarator name
```c
struct S { int : 3; int x; unsigned : -1; int; char *; };
```
```
t.c:1:28: error: anonymous bit-field has negative width (-1)  <err_anon_bitfield_has_negative_width:Error>
t.c:1:43: warning: declaration does not declare anything [-Wmissing-declarations]  <ext_no_declarators:ExtWarn>
t.c:1:54: error: expected member name or ';' after declaration specifiers  <err_expected_member_name_or_semi:Error>
```
-pedantic: same.
-pedantic-errors makes errors of: `1:43 declaration does not declare anything [-Wmissing-declarations]`
AST:
```
RecordDecl col:8 invalid struct S definition
  FieldDecl col:12 'int'
  FieldDecl col:25 x 'int'
  FieldDecl col:28 invalid 'unsigned int'
  FieldDecl col:48 invalid 'char *'
```

#### 7.42 storage class after type, qualifiers after declarator (C allows any order of specifiers)
```c
int static a;
int const volatile b;
const int static extern c;
```
```
t.c:3:18: error: cannot combine with previous 'static' declaration specifier  <err_invalid_decl_spec_combination:Error>
```
-pedantic: same.
AST:
```
VarDecl col:12 a 'int' static
VarDecl col:20 b 'const volatile int'
VarDecl col:25 c 'const int' static
```

#### 7.43 old-style: declarator list then braces at file scope ('{' after object declarator)
```c
int x { 1 };
int y;
int z = 1 { };
int w;
```
```
t.c:1:6: error: expected ';' after top level declarator  <err_invalid_token_after_toplevel_declarator:Error>
      fix-it:{1:6-1:6}:";"
t.c:3:10: error: expected ';' after top level declarator  <err_invalid_token_after_toplevel_declarator:Error>
      fix-it:{3:10-3:10}:";"
```
-pedantic: same.
AST:
```
VarDecl col:5 x 'int'
VarDecl col:5 y 'int'
VarDecl col:5 z 'int' cinit
VarDecl col:5 w 'int'
```

## 8. Error limit and nesting limits

#### 8.01 `-ferror-limit` (25 lines `int aN[-1];`)
Default: `clang -###` shows the driver passing `"-ferror-limit" "19"` to cc1 (with an explicit
`-ferror-limit=20` it passes 20). Output: 19 errors `t.c:L:C: error: 'aN' declared as an array
with a negative size`, then
```
fatal error: too many errors emitted, stopping now [-ferror-limit=]
20 errors generated.
```
The fatal line has no location. The flag tag is literally `[-ferror-limit=]`. The fatal error
takes the place of the (limit+1)th error; the summary line counts it. With
`-fno-caret-diagnostics` the `N errors generated.` line is not printed.
- The fatal error silences, it does not stop the work: nothing more is printed on stderr (no
  later warning, no later error, not even a later `file not found` fatal error), but Clang keeps
  preprocessing and parsing to the end. With `-E` the whole preprocessed text comes out on stdout
  (later `#include`s are entered, later macros take effect, `-E -dM` lists the macros defined
  after the limit), exit status 1; with `-fsyntax-only` a header included after the limit is
  opened and the declarations after it are in the AST.
- Any fatal error silences the same way (DiagnosticIDs::ProcessDiag: from the next diagnostic
  that is not a note on): in `const char *s = "\q"` followed by a missing `#include` and `;`,
  the `#include` is read first (looking for an adjacent string literal), and its fatal error is
  the only line: the escape diagnostic of the string comes after it and is silenced. The notes
  right after a fatal error are still printed (the bracket-depth note).
- `-ferror-limit=1` on a file with **one** error: just that error, no fatal. On a file with two:
  one error, then the fatal error.
- `-ferror-limit=0`: no limit (all 25 shown).
- Notes go with their error: 22 lines `int bN; long bN;` with `-ferror-limit=2` give 2× (error
  `redefinition of 'bN' with a different type: 'long' vs 'int'` + note `previous definition
  is here`), then the fatal error.
- Warnings do not count. 30 lines `signed signed int wN;` + 1 error give `30 warnings and 1
  error generated.`. A warning that comes after the limit is reached is still printed until the
  next error triggers the fatal one: with `-ferror-limit=2`, the output is error, error,
  warning, fatal. With `-Werror` the warnings become errors (`[-Werror,-Wduplicate-decl-specifier]`)
  and count: 19 of them, then the fatal error.
- .td: `err_too_many_errors` in DiagnosticCommonKinds.td is `Error<"too many errors emitted,
  stopping now">, DefaultFatal`; the ` [-ferror-limit=]` tag is added by the printer.

#### 8.02 `-fbracket-depth` (default 256)
| Input (`int ` + N nested openers + `x` + closers + `;\nint after;`) | Result |
|---|---|
| `(`×255, `(`×256 | no diagnostics |
| `(`×257 | `t.c:1:261: fatal error: bracket nesting level exceeded maximum of 256` + `t.c:1:261: note: use -fbracket-depth=N to increase maximum nesting level` |
| `(*`×257 (pointer declarators) | same at 1:517, the 257th `(` |
| `{`×257 in an initializer `int x = {{...1...}};` | same at the 257th `{` (1:265); with 255 or 256 braces, only `warning: too many braces around scalar initializer [-Wmany-braces-around-scalar-init]` for each brace level |
| 257 nested `struct Sk {` | same at the 257th `{` |
| `(`×257 in an initializer expression | same |
| `[1]`×300 (array dimensions, not nested) | no limit, no diagnostic |
| `*`×100000 (no parens) | `t.c:1:1: warning: stack nearly exhausted; compilation time may suffer, and crashes due to stack overflow are likely [-Wstack-exhausted]`, and nothing else |
| `-fbracket-depth=10`, `(`×255 | `t.c:1:15: fatal error: bracket nesting level exceeded maximum of 10` + note |

- The caret is on the first opener that exceeds the depth. All of `(`, `[` and `{` count
  together: each parser BalancedDelimiterTracker increments one shared depth counter.
- The error is DefaultFatal (`err_bracket_depth_exceeded : Error<"bracket nesting level exceeded
  maximum of %0">, DefaultFatal`; `note_bracket_depth : Note<"use -fbracket-depth=N to increase
  maximum nesting level">`), so nothing after it is reported: a following `int y[-1];` is not
  diagnosed. With `-fbracket-depth=400`, the 300-paren file is accepted.
