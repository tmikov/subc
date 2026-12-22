// RUN: %subc --target=arm64-apple-macos -fsyntax-only -Xsubc-layout-asserts %s | %filecheck %s

// The declared types on a macOS target: block pointers; an unavailable object or function is
// declared once more, which is no use of it; an `overloadable` function is not, but a function of
// the same name without the attribute is.

typedef __builtin_va_list va_list;
typedef void (^Block)(int);
typedef struct Task *Task;
struct Queue { Block block; int (^const *plain)(void); struct { Block b; } in; };
void run(struct Queue *, Block, void (^)(Task, va_list));
int gone(Task) __attribute__((unavailable));
extern int goneToo __attribute__((availability(macos, unavailable)));
int absolute(int) __attribute__((overloadable));
float absolute(float) __attribute__((overloadable));
double absolute(double);
Block current;

// CHECK: # 1 "subc-assertions"
// CHECK-NEXT: _Static_assert(sizeof(va_list) == 8, "sizeof va_list");
// CHECK-NEXT: _Static_assert(_Alignof(va_list) == 8, "_Alignof va_list");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(va_list, __builtin_va_list), "type va_list");
// CHECK-NEXT: _Static_assert(sizeof(Block) == 8, "sizeof Block");
// CHECK-NEXT: _Static_assert(_Alignof(Block) == 8, "_Alignof Block");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(Block, void (^)(int)), "type Block");
// CHECK-NEXT: _Static_assert(sizeof(Task) == 8, "sizeof Task");
// CHECK-NEXT: _Static_assert(_Alignof(Task) == 8, "_Alignof Task");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(Task, struct Task *), "type Task");
// CHECK-NEXT: _Static_assert(sizeof(struct Queue) == 24, "sizeof struct Queue");
// CHECK-NEXT: _Static_assert(_Alignof(struct Queue) == 8, "_Alignof struct Queue");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct Queue, block) == 0, "offsetof struct Queue block");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct Queue *)0)->block), Block), "type struct Queue block");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct Queue, plain) == 8, "offsetof struct Queue plain");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct Queue *)0)->plain), int (^const *)(void)), "type struct Queue plain");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct Queue, in) == 16, "offsetof struct Queue in");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct Queue, in.b) == 16, "offsetof struct Queue in.b");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct Queue *)0)->in.b), Block), "type struct Queue in.b");
// CHECK-NEXT: extern __typeof__(void (struct Queue *, Block, void (^)(Task, va_list))) run; /* type run */
// CHECK-NEXT: extern __typeof__(int (Task)) gone; /* type gone */
// CHECK-NEXT: extern __typeof__(int) goneToo; /* type goneToo */
// CHECK-NEXT: extern __typeof__(double (double)) absolute; /* type absolute */
// CHECK-NEXT: extern __typeof__(Block) current; /* type current */
