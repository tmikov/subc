// RUN: %subc --target=x86_64-linux-gnu -fsyntax-only -Xsubc-layout-asserts %s | %filecheck %s
// RUN: %subc --target=aarch64-linux-gnu -fsyntax-only -Xsubc-layout-asserts %s | %filecheck %s

// On Linux, as in GCC, a pointer to a function declared with `noreturn` does not keep the alignment
// of a typedef name; every other type keeps it, where Clang loses it too.
// LAYOUT-DIFFERS: x86_64-linux-gnu sizeof struct Array
// LAYOUT-DIFFERS: x86_64-linux-gnu _Alignof struct Array
// LAYOUT-DIFFERS: x86_64-linux-gnu offsetof struct Array p
// LAYOUT-DIFFERS: x86_64-linux-gnu sizeof struct NamedArray
// LAYOUT-DIFFERS: x86_64-linux-gnu _Alignof struct NamedArray
// LAYOUT-DIFFERS: x86_64-linux-gnu offsetof struct NamedArray p
// LAYOUT-DIFFERS: x86_64-linux-gnu sizeof struct Pointer
// LAYOUT-DIFFERS: x86_64-linux-gnu _Alignof struct Pointer
// LAYOUT-DIFFERS: x86_64-linux-gnu offsetof struct Pointer p
// LAYOUT-DIFFERS: x86_64-linux-gnu _Alignof Under
// LAYOUT-DIFFERS: x86_64-linux-gnu value InTypeName
// LAYOUT-DIFFERS: aarch64-linux-gnu sizeof struct Array
// LAYOUT-DIFFERS: aarch64-linux-gnu _Alignof struct Array
// LAYOUT-DIFFERS: aarch64-linux-gnu offsetof struct Array p
// LAYOUT-DIFFERS: aarch64-linux-gnu sizeof struct NamedArray
// LAYOUT-DIFFERS: aarch64-linux-gnu _Alignof struct NamedArray
// LAYOUT-DIFFERS: aarch64-linux-gnu offsetof struct NamedArray p
// LAYOUT-DIFFERS: aarch64-linux-gnu sizeof struct Pointer
// LAYOUT-DIFFERS: aarch64-linux-gnu _Alignof struct Pointer
// LAYOUT-DIFFERS: aarch64-linux-gnu offsetof struct Pointer p
// LAYOUT-DIFFERS: aarch64-linux-gnu _Alignof Under
// LAYOUT-DIFFERS: aarch64-linux-gnu value InTypeName
// Nor does one whose function type has the attribute already, where Clang keeps the alignment.
// LAYOUT-DIFFERS: x86_64-linux-gnu sizeof struct HadIt
// LAYOUT-DIFFERS: x86_64-linux-gnu _Alignof struct HadIt
// LAYOUT-DIFFERS: x86_64-linux-gnu offsetof struct HadIt p
// LAYOUT-DIFFERS: x86_64-linux-gnu sizeof struct HadItConst
// LAYOUT-DIFFERS: x86_64-linux-gnu _Alignof struct HadItConst
// LAYOUT-DIFFERS: x86_64-linux-gnu offsetof struct HadItConst p
// LAYOUT-DIFFERS: x86_64-linux-gnu sizeof struct HadItAgain
// LAYOUT-DIFFERS: x86_64-linux-gnu _Alignof struct HadItAgain
// LAYOUT-DIFFERS: x86_64-linux-gnu offsetof struct HadItAgain p
// LAYOUT-DIFFERS: x86_64-linux-gnu _Alignof NeverNever
// LAYOUT-DIFFERS: aarch64-linux-gnu sizeof struct HadIt
// LAYOUT-DIFFERS: aarch64-linux-gnu _Alignof struct HadIt
// LAYOUT-DIFFERS: aarch64-linux-gnu offsetof struct HadIt p
// LAYOUT-DIFFERS: aarch64-linux-gnu sizeof struct HadItConst
// LAYOUT-DIFFERS: aarch64-linux-gnu _Alignof struct HadItConst
// LAYOUT-DIFFERS: aarch64-linux-gnu offsetof struct HadItConst p
// LAYOUT-DIFFERS: aarch64-linux-gnu sizeof struct HadItAgain
// LAYOUT-DIFFERS: aarch64-linux-gnu _Alignof struct HadItAgain
// LAYOUT-DIFFERS: aarch64-linux-gnu offsetof struct HadItAgain p
// LAYOUT-DIFFERS: aarch64-linux-gnu _Alignof NeverNever

#include "Inputs/noreturn-aligned.h"

// CHECK: # 1 "subc-assertions"
// CHECK-NEXT: _Static_assert(sizeof(High) == 8, "sizeof High");
// CHECK-NEXT: _Static_assert(_Alignof(High) == 16, "_Alignof High");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(High, void (*)(void)), "type High");
// CHECK-NEXT: _Static_assert(sizeof(Low) == 8, "sizeof Low");
// CHECK-NEXT: _Static_assert(_Alignof(Low) == 1, "_Alignof Low");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(Low, void (*)(void)), "type Low");
// CHECK-NEXT: _Static_assert(sizeof(Again) == 8, "sizeof Again");
// CHECK-NEXT: _Static_assert(_Alignof(Again) == 16, "_Alignof Again");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(Again, High), "type Again");
// CHECK-NEXT: _Static_assert(sizeof(Never) == 8, "sizeof Never");
// CHECK-NEXT: _Static_assert(_Alignof(Never) == 16, "_Alignof Never");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(Never, Never), "name Never"); /* void (*)(void) __attribute__((noreturn)) */
// CHECK-NEXT: _Static_assert(sizeof(Lows) == 16, "sizeof Lows");
// CHECK-NEXT: _Static_assert(_Alignof(Lows) == 1, "_Alignof Lows");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(Lows, Low[2]), "type Lows");
// CHECK-NEXT: _Static_assert(sizeof(ToHigh) == 8, "sizeof ToHigh");
// CHECK-NEXT: _Static_assert(_Alignof(ToHigh) == 32, "_Alignof ToHigh");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(ToHigh, High *), "type ToHigh");
// CHECK-NEXT: _Static_assert(sizeof(struct Plain) == 32, "sizeof struct Plain");
// CHECK-NEXT: _Static_assert(_Alignof(struct Plain) == 16, "_Alignof struct Plain");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct Plain, c) == 0, "offsetof struct Plain c");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct Plain *)0)->c), char), "type struct Plain c");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct Plain, p) == 16, "offsetof struct Plain p");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct Plain *)0)->p), High), "type struct Plain p");
// CHECK-NEXT: _Static_assert(sizeof(struct After) == 16, "sizeof struct After");
// CHECK-NEXT: _Static_assert(_Alignof(struct After) == 8, "_Alignof struct After");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct After, c) == 0, "offsetof struct After c");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct After *)0)->c), char), "type struct After c");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct After, p) == 8, "offsetof struct After p");
// CHECK-NEXT: _Static_assert(sizeof(struct Before) == 16, "sizeof struct Before");
// CHECK-NEXT: _Static_assert(_Alignof(struct Before) == 8, "_Alignof struct Before");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct Before, c) == 0, "offsetof struct Before c");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct Before *)0)->c), char), "type struct Before c");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct Before, p) == 8, "offsetof struct Before p");
// CHECK-NEXT: _Static_assert(sizeof(struct Between) == 16, "sizeof struct Between");
// CHECK-NEXT: _Static_assert(_Alignof(struct Between) == 8, "_Alignof struct Between");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct Between, c) == 0, "offsetof struct Between c");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct Between *)0)->c), char), "type struct Between c");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct Between, p) == 8, "offsetof struct Between p");
// CHECK-NEXT: _Static_assert(sizeof(struct Grouped) == 16, "sizeof struct Grouped");
// CHECK-NEXT: _Static_assert(_Alignof(struct Grouped) == 8, "_Alignof struct Grouped");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct Grouped, c) == 0, "offsetof struct Grouped c");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct Grouped *)0)->c), char), "type struct Grouped c");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct Grouped, p) == 8, "offsetof struct Grouped p");
// CHECK-NEXT: _Static_assert(sizeof(struct Lower) == 16, "sizeof struct Lower");
// CHECK-NEXT: _Static_assert(_Alignof(struct Lower) == 8, "_Alignof struct Lower");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct Lower, c) == 0, "offsetof struct Lower c");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct Lower *)0)->c), char), "type struct Lower c");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct Lower, p) == 8, "offsetof struct Lower p");
// CHECK-NEXT: _Static_assert(sizeof(struct OfTwo) == 16, "sizeof struct OfTwo");
// CHECK-NEXT: _Static_assert(_Alignof(struct OfTwo) == 8, "_Alignof struct OfTwo");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct OfTwo, c) == 0, "offsetof struct OfTwo c");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct OfTwo *)0)->c), char), "type struct OfTwo c");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct OfTwo, p) == 8, "offsetof struct OfTwo p");
// CHECK-NEXT: _Static_assert(sizeof(struct Second) == 32, "sizeof struct Second");
// CHECK-NEXT: _Static_assert(_Alignof(struct Second) == 16, "_Alignof struct Second");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct Second, c) == 0, "offsetof struct Second c");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct Second *)0)->c), char), "type struct Second c");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct Second, p) == 16, "offsetof struct Second p");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct Second *)0)->p), High), "type struct Second p");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct Second, q) == 24, "offsetof struct Second q");
// CHECK-NEXT: _Static_assert(sizeof(struct Own) == 64, "sizeof struct Own");
// CHECK-NEXT: _Static_assert(_Alignof(struct Own) == 32, "_Alignof struct Own");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct Own, c) == 0, "offsetof struct Own c");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct Own *)0)->c), char), "type struct Own c");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct Own, p) == 32, "offsetof struct Own p");
// CHECK-NEXT: _Static_assert(sizeof(HighNever) == 8, "sizeof HighNever");
// CHECK-NEXT: _Static_assert(_Alignof(HighNever) == 8, "_Alignof HighNever");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(HighNever, HighNever), "name HighNever"); /* void (*)(void) __attribute__((noreturn)) */
// CHECK-NEXT: _Static_assert(sizeof(LowNever) == 8, "sizeof LowNever");
// CHECK-NEXT: _Static_assert(_Alignof(LowNever) == 8, "_Alignof LowNever");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(LowNever, LowNever), "name LowNever"); /* void (*)(void) __attribute__((noreturn)) */
// CHECK-NEXT: _Static_assert(sizeof(struct Array) == 17, "sizeof struct Array");
// CHECK-NEXT: _Static_assert(_Alignof(struct Array) == 1, "_Alignof struct Array");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct Array, c) == 0, "offsetof struct Array c");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct Array *)0)->c), char), "type struct Array c");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct Array, p) == 1, "offsetof struct Array p");
// CHECK-NEXT: _Static_assert(sizeof(struct NamedArray) == 17, "sizeof struct NamedArray");
// CHECK-NEXT: _Static_assert(_Alignof(struct NamedArray) == 1, "_Alignof struct NamedArray");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct NamedArray, c) == 0, "offsetof struct NamedArray c");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct NamedArray *)0)->c), char), "type struct NamedArray c");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct NamedArray, p) == 1, "offsetof struct NamedArray p");
// CHECK-NEXT: _Static_assert(sizeof(struct Pointer) == 64, "sizeof struct Pointer");
// CHECK-NEXT: _Static_assert(_Alignof(struct Pointer) == 32, "_Alignof struct Pointer");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct Pointer, c) == 0, "offsetof struct Pointer c");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct Pointer *)0)->c), char), "type struct Pointer c");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct Pointer, p) == 32, "offsetof struct Pointer p");
// CHECK-NEXT: extern __typeof__(under) under; /* name under: void (**)(void) __attribute__((noreturn)) */
// CHECK-NEXT: _Static_assert(sizeof(Under) == 8, "sizeof Under");
// CHECK-NEXT: _Static_assert(_Alignof(Under) == 16, "_Alignof Under");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(Under, Under), "name Under"); /* void (*)(void) __attribute__((noreturn)) */
// CHECK-NEXT: _Static_assert((unsigned long long)(InTypeName) == 0x10ULL && ((InTypeName) <= 0) == 0, "value InTypeName");
// CHECK-NEXT: _Static_assert(_Generic(InTypeName, int: 1, default: 0), "type InTypeName");
// CHECK-NEXT: _Static_assert(sizeof(struct Had) == 32, "sizeof struct Had");
// CHECK-NEXT: _Static_assert(_Alignof(struct Had) == 16, "_Alignof struct Had");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct Had, c) == 0, "offsetof struct Had c");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct Had *)0)->c), char), "type struct Had c");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct Had, p) == 16, "offsetof struct Had p");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct Had *)0)->p), Never), "type struct Had p");
// CHECK-NEXT: _Static_assert(sizeof(struct HadIt) == 16, "sizeof struct HadIt");
// CHECK-NEXT: _Static_assert(_Alignof(struct HadIt) == 8, "_Alignof struct HadIt");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct HadIt, c) == 0, "offsetof struct HadIt c");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct HadIt *)0)->c), char), "type struct HadIt c");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct HadIt, p) == 8, "offsetof struct HadIt p");
// CHECK-NEXT: _Static_assert(sizeof(struct HadItConst) == 16, "sizeof struct HadItConst");
// CHECK-NEXT: _Static_assert(_Alignof(struct HadItConst) == 8, "_Alignof struct HadItConst");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct HadItConst, c) == 0, "offsetof struct HadItConst c");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct HadItConst *)0)->c), char), "type struct HadItConst c");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct HadItConst, p) == 8, "offsetof struct HadItConst p");
// CHECK-NEXT: _Static_assert(sizeof(NeverNever) == 8, "sizeof NeverNever");
// CHECK-NEXT: _Static_assert(_Alignof(NeverNever) == 8, "_Alignof NeverNever");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(NeverNever, NeverNever), "name NeverNever"); /* void (*)(void) __attribute__((noreturn)) */
// CHECK-NEXT: _Static_assert(sizeof(AlignedAgain) == 8, "sizeof AlignedAgain");
// CHECK-NEXT: _Static_assert(_Alignof(AlignedAgain) == 16, "_Alignof AlignedAgain");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(AlignedAgain, HighNever), "type AlignedAgain");
// CHECK-NEXT: _Static_assert(sizeof(struct HadItAgain) == 16, "sizeof struct HadItAgain");
// CHECK-NEXT: _Static_assert(_Alignof(struct HadItAgain) == 8, "_Alignof struct HadItAgain");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct HadItAgain, c) == 0, "offsetof struct HadItAgain c");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct HadItAgain *)0)->c), char), "type struct HadItAgain c");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct HadItAgain, p) == 8, "offsetof struct HadItAgain p");
// CHECK-NEXT: _Static_assert(sizeof(struct HadItUnder) == 16, "sizeof struct HadItUnder");
// CHECK-NEXT: _Static_assert(_Alignof(struct HadItUnder) == 8, "_Alignof struct HadItUnder");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct HadItUnder, c) == 0, "offsetof struct HadItUnder c");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct HadItUnder *)0)->c), char), "type struct HadItUnder c");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct HadItUnder, p) == 8, "offsetof struct HadItUnder p");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct HadItUnder *)0)->p), Never *), "type struct HadItUnder p");
