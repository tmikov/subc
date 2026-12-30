// RUN: %subc --target=x86_64-linux-gnu -fsyntax-only -Xsubc-layout-asserts -Xsubc-bit-field-objects %s | %filecheck %s

// Types with the attribute `noreturn`. That of a function itself is left out of the type that the
// function or the typedef name is compared with, and is in the comment; anywhere else no type name
// has it that is C to both GCC and Clang, so that only the comment has the type. A typedef name of
// such a type is a type name like any other. tests/layout/check_layout_assertions.py compiles the
// output after this file's preprocessed text with GCC and Clang.

typedef void Ends(int) __attribute__((noreturn));
typedef void (*Never)(int) __attribute__((noreturn));
typedef Never Nevers[2];
void ends(int) __attribute__((noreturn));
__attribute__((noreturn)) void (*ends_too(int))(void);
_Noreturn void not_in_type(int);
Ends by_name;
void (*pointer)(int) __attribute__((noreturn));
void (*const table[2])(int) __attribute__((noreturn)) = {ends, ends};
Never by_pointer_name;
void takes(void (*)(int) __attribute__((noreturn)));
void takes_by_name(Never, Ends *);
void (*__attribute__((noreturn)) gives(int))(void);
void ends_and_takes(void (*)(int) __attribute__((noreturn))) __attribute__((noreturn));
struct S {
  void (*f)(int) __attribute__((noreturn));
  Never g;
  int after;
};

// CHECK: # 1 "subc-assertions"
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(Ends, void (int)), "type Ends"); /* void (int) __attribute__((noreturn)) */
// CHECK-NEXT: _Static_assert(sizeof(Never) == 8, "sizeof Never");
// CHECK-NEXT: _Static_assert(_Alignof(Never) == 8, "_Alignof Never");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(Never, Never), "name Never"); /* void (*)(int) __attribute__((noreturn)) */
// CHECK-NEXT: _Static_assert(sizeof(Nevers) == 16, "sizeof Nevers");
// CHECK-NEXT: _Static_assert(_Alignof(Nevers) == 8, "_Alignof Nevers");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(Nevers, Never[2]), "type Nevers");
// CHECK-NEXT: extern __typeof__(void (int)) ends; /* type ends: void (int) __attribute__((noreturn)) */
// CHECK-NEXT: extern __typeof__(void (*(int))(void)) ends_too; /* type ends_too: void (*(int) __attribute__((noreturn)))(void) */
// CHECK-NEXT: extern __typeof__(void (int)) not_in_type; /* type not_in_type */
// CHECK-NEXT: extern __typeof__(Ends) by_name; /* type by_name */
// CHECK-NEXT: extern __typeof__(pointer) pointer; /* name pointer: void (*)(int) __attribute__((noreturn)) */
// CHECK-NEXT: extern __typeof__(table) table; /* name table: void (*const [2])(int) __attribute__((noreturn)) */
// CHECK-NEXT: extern __typeof__(Never) by_pointer_name; /* type by_pointer_name */
// CHECK-NEXT: extern __typeof__(takes) takes; /* name takes: void (void (*)(int) __attribute__((noreturn))) */
// CHECK-NEXT: extern __typeof__(void (Never, Ends *)) takes_by_name; /* type takes_by_name */
// CHECK-NEXT: extern __typeof__(gives) gives; /* name gives: void (*(int))(void) __attribute__((noreturn)) */
// CHECK-NEXT: extern __typeof__(ends_and_takes) ends_and_takes; /* name ends_and_takes: void (void (*)(int) __attribute__((noreturn))) __attribute__((noreturn)) */
// CHECK-NEXT: _Static_assert(sizeof(struct S) == 24, "sizeof struct S");
// CHECK-NEXT: _Static_assert(_Alignof(struct S) == 8, "_Alignof struct S");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct S, f) == 0, "offsetof struct S f");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct S, g) == 8, "offsetof struct S g");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct S *)0)->g), Never), "type struct S g");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct S, after) == 16, "offsetof struct S after");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct S *)0)->after), int), "type struct S after");
// CHECK-NEXT: # 1 "subc-bit-fields"
