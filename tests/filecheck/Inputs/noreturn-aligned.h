// Typedef names with an alignment, on declarations with the attribute `noreturn` and without it.

typedef void (*High)(void) __attribute__((aligned(16)));
typedef void (*Low)(void) __attribute__((aligned(1)));
typedef High Again;
typedef void (*Never)(void) __attribute__((noreturn, aligned(16)));
typedef Low Lows[2];
typedef High *ToHigh __attribute__((aligned(32)));

// All of the type is a pointer to a function: GCC and Clang agree.
struct Plain { char c; High p; };
struct After { char c; High p __attribute__((noreturn)); };
struct Before { char c; __attribute__((noreturn)) High p; };
struct Between { char c; High __attribute__((noreturn)) p; };
struct Grouped { char c; High (__attribute__((noreturn)) p); };
struct Lower { char c; Low p __attribute__((noreturn)); };
struct OfTwo { char c; Again p __attribute__((noreturn)); };
struct Second { char c; High p, q __attribute__((noreturn)); };
struct Own { char c; High p __attribute__((noreturn, aligned(32))); };
typedef High HighNever __attribute__((noreturn));
typedef Low LowNever __attribute__((noreturn));

// Other types, on which GCC ignores the attribute.
struct Array { char c; Low p[2] __attribute__((noreturn)); };
struct NamedArray { char c; Lows p __attribute__((noreturn)); };
struct Pointer { char c; ToHigh p __attribute__((noreturn)); };
High *under __attribute__((noreturn));
typedef __typeof__(*under) Under;
enum { InTypeName = _Alignof(High __attribute__((noreturn))) };

// The function type has the attribute already.
struct Had { char c; Never p; };
struct HadIt { char c; Never p __attribute__((noreturn)); };
struct HadItConst { char c; const Never p __attribute__((noreturn)); };
typedef Never NeverNever __attribute__((noreturn));
typedef HighNever AlignedAgain __attribute__((aligned(16)));
struct HadItAgain { char c; AlignedAgain p __attribute__((noreturn)); };
struct HadItUnder { char c; Never *p __attribute__((noreturn)); };
