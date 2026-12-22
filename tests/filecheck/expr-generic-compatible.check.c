// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 --target=x86_64-linux-gnu "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o; echo END; } | %filecheck %s

// _Generic: the associations whose types are compatible with an earlier one's, each pair in the
// order of the associations, whatever groups of types are compared: types compatible with types
// of other sizes or parameters (an array of unknown size, a function without a prototype, a
// transparent union parameter, anywhere in the type) matching earlier and later associations.
// clang-format off
enum E { E0 }; enum F { F0 = -1 }; struct S; typedef int I; typedef enum E TE; typedef enum F TF;
int i;
int g1 = _Generic(i, TE: 1, unsigned: 2, int: 3, TF: 4, TE: 5, default: 6);
int g2 = _Generic(i, int (*)[]: 1, int (*)[3]: 2, int (*)[4]: 3, long (*)[3]: 4, int (*)[3]: 5);
int g3 = _Generic(i, int (*)(): 1, int (*)(int): 2, int (*)(long): 3, int (*)(char): 4,
                  long (*)(): 5, int (*)(I): 6);
int g4 = _Generic(i, struct S *: 1, const struct S *: 2, struct S *const: 3, struct S *: 4,
                  struct S **: 5, I *: 6, int *: 7, enum E *: 8, unsigned *: 9);
int g5 = _Generic(i, int (*(*)[2])(void): 1, int (*(*)[])(void): 2, int (*(*)[2])(int): 3,
                  int (*(*)[2])(): 4, char: 5, signed char: 6, unsigned char: 7, char: 8);
int g6 = _Generic(int, int[]: 1, int[2]: 2, int[3]: 3, const int[2]: 4, const int[]: 5,
                  int(void): 6, int(): 7, I: 8, int: 9);
typedef union __attribute__((transparent_union)) { int *p; long *q; } TU;
int w1 = _Generic(i, void (*)(TU): 1, void (*)(int *): 2, void (*)(long *): 3, void (*)(char *): 4);
int w2 = _Generic(i, void (*)(int *): 1, void (*)(TU): 2);
int w3 = _Generic(i, void (*)(int[3]): 1, void (*)(int *): 2, void (*)(const int): 3,
                  void (*)(int): 4);
int w4 = _Generic(i, void (*)(void (void)): 1, void (*)(void (*)(void)): 2, void (*)(enum E): 3,
                  void (*)(unsigned): 4);
int w5 = _Generic(i, int (*)[3]: 1, int (*)[]: 2, int (*)[4]: 3, int (*)[3]: 4, long (*)[]: 5);
int w6 = _Generic(i, void (*)(int): 1, void (*)(): 2, void (*)(long): 3, void (*)(int): 4,
                  void (*)(char): 5, void (*)(int, ...): 6);
int w7 = _Generic(i, void (*)(int (*)[3]): 1, void (*)(int (*)[]): 2, void (*)(int (*)[4]): 3,
                  void (*)(void (*)()): 4, void (*)(void (*)(int)): 5);
int w8 = _Generic(i, int (*(*)[])(int): 1, int (*(*)[2])(): 2, int (*(*)[3])(int): 3);
// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== {{$}}
// CHECK-NEXT: {{.*}}.c:10:29: error: type 'unsigned int' in generic association compatible with previously specified type 'TE' (aka 'enum E')
// CHECK-NEXT: {{.*}}.c:10:22: note: compatible type 'TE' (aka 'enum E') specified here
// CHECK-NEXT: {{.*}}.c:10:57: error: type 'TE' (aka 'enum E') in generic association compatible with previously specified type 'TE'
// CHECK-NEXT: {{.*}}.c:10:22: note: compatible type 'TE' (aka 'enum E') specified here
// CHECK-NEXT: {{.*}}.c:10:57: error: type 'TE' (aka 'enum E') in generic association compatible with previously specified type 'unsigned int'
// CHECK-NEXT: {{.*}}.c:10:29: note: compatible type 'unsigned int' specified here
// CHECK-NEXT: {{.*}}.c:10:50: error: type 'TF' (aka 'enum F') in generic association compatible with previously specified type 'int'
// CHECK-NEXT: {{.*}}.c:10:42: note: compatible type 'int' specified here
// CHECK-NEXT: {{.*}}.c:11:36: error: type 'int (*)[3]' in generic association compatible with previously specified type 'int (*)[]'
// CHECK-NEXT: {{.*}}.c:11:22: note: compatible type 'int (*)[]' specified here
// CHECK-NEXT: {{.*}}.c:11:51: error: type 'int (*)[4]' in generic association compatible with previously specified type 'int (*)[]'
// CHECK-NEXT: {{.*}}.c:11:22: note: compatible type 'int (*)[]' specified here
// CHECK-NEXT: {{.*}}.c:11:82: error: type 'int (*)[3]' in generic association compatible with previously specified type 'int (*)[]'
// CHECK-NEXT: {{.*}}.c:11:22: note: compatible type 'int (*)[]' specified here
// CHECK-NEXT: {{.*}}.c:11:82: error: type 'int (*)[3]' in generic association compatible with previously specified type 'int (*)[3]'
// CHECK-NEXT: {{.*}}.c:11:36: note: compatible type 'int (*)[3]' specified here
// CHECK-NEXT: {{.*}}.c:12:36: error: type 'int (*)(int)' in generic association compatible with previously specified type 'int (*)()'
// CHECK-NEXT: {{.*}}.c:12:22: note: compatible type 'int (*)()' specified here
// CHECK-NEXT: {{.*}}.c:12:53: error: type 'int (*)(long)' in generic association compatible with previously specified type 'int (*)()'
// CHECK-NEXT: {{.*}}.c:12:22: note: compatible type 'int (*)()' specified here
// CHECK-NEXT: {{.*}}.c:13:34: error: type 'int (*)(I)' (aka 'int (*)(int)') in generic association compatible with previously specified type 'int (*)()'
// CHECK-NEXT: {{.*}}.c:12:22: note: compatible type 'int (*)()' specified here
// CHECK-NEXT: {{.*}}.c:13:34: error: type 'int (*)(I)' (aka 'int (*)(int)') in generic association compatible with previously specified type 'int (*)(int)'
// CHECK-NEXT: {{.*}}.c:12:36: note: compatible type 'int (*)(int)' specified here
// CHECK-NEXT: {{.*}}.c:14:78: error: type 'struct S *' in generic association compatible with previously specified type 'struct S *'
// CHECK-NEXT: {{.*}}.c:14:22: note: compatible type 'struct S *' specified here
// CHECK-NEXT: {{.*}}.c:14:58: warning: due to lvalue conversion of the controlling expression, association of type 'struct S *const' will never be selected because it is qualified
// CHECK-NEXT: {{.*}}.c:15:43: error: type 'int *' in generic association compatible with previously specified type 'I *' (aka 'int *')
// CHECK-NEXT: {{.*}}.c:15:35: note: compatible type 'I *' (aka 'int *') specified here
// CHECK-NEXT: {{.*}}.c:15:66: error: type 'unsigned int *' in generic association compatible with previously specified type 'enum E *'
// CHECK-NEXT: {{.*}}.c:15:53: note: compatible type 'enum E *' specified here
// CHECK-NEXT: {{.*}}.c:16:46: error: type 'int (*(*)[])(void)' in generic association compatible with previously specified type 'int (*(*)[2])(void)'
// CHECK-NEXT: {{.*}}.c:16:22: note: compatible type 'int (*(*)[2])(void)' specified here
// CHECK-NEXT: {{.*}}.c:17:19: error: type 'int (*(*)[2])()' in generic association compatible with previously specified type 'int (*(*)[2])(void)'
// CHECK-NEXT: {{.*}}.c:16:22: note: compatible type 'int (*(*)[2])(void)' specified here
// CHECK-NEXT: {{.*}}.c:17:19: error: type 'int (*(*)[2])()' in generic association compatible with previously specified type 'int (*(*)[])(void)'
// CHECK-NEXT: {{.*}}.c:16:46: note: compatible type 'int (*(*)[])(void)' specified here
// CHECK-NEXT: {{.*}}.c:17:19: error: type 'int (*(*)[2])()' in generic association compatible with previously specified type 'int (*(*)[2])(int)'
// CHECK-NEXT: {{.*}}.c:16:69: note: compatible type 'int (*(*)[2])(int)' specified here
// CHECK-NEXT: {{.*}}.c:17:82: error: type 'char' in generic association compatible with previously specified type 'char'
// CHECK-NEXT: {{.*}}.c:17:39: note: compatible type 'char' specified here
// CHECK-NEXT: {{.*}}.c:18:34: error: type 'int[2]' in generic association compatible with previously specified type 'int[]'
// CHECK-NEXT: {{.*}}.c:18:24: note: compatible type 'int[]' specified here
// CHECK-NEXT: {{.*}}.c:18:45: error: type 'int[3]' in generic association compatible with previously specified type 'int[]'
// CHECK-NEXT: {{.*}}.c:18:24: note: compatible type 'int[]' specified here
// CHECK-NEXT: {{.*}}.c:18:79: error: type 'const int[]' in generic association compatible with previously specified type 'const int[2]'
// CHECK-NEXT: {{.*}}.c:18:62: note: compatible type 'const int[2]' specified here
// CHECK-NEXT: {{.*}}.c:19:33: error: type 'int ()' in generic association compatible with previously specified type 'int (void)'
// CHECK-NEXT: {{.*}}.c:19:19: note: compatible type 'int (void)' specified here
// CHECK-NEXT: {{.*}}.c:19:49: error: type 'int' in generic association compatible with previously specified type 'I' (aka 'int')
// CHECK-NEXT: {{.*}}.c:19:43: note: compatible type 'I' (aka 'int') specified here
// CHECK-NEXT: {{.*}}.c:21:39: error: type 'void (*)(int *)' in generic association compatible with previously specified type 'void (*)(TU)'
// CHECK-NEXT: {{.*}}.c:21:22: note: compatible type 'void (*)(TU)' specified here
// CHECK-NEXT: {{.*}}.c:21:59: error: type 'void (*)(long *)' in generic association compatible with previously specified type 'void (*)(TU)'
// CHECK-NEXT: {{.*}}.c:21:22: note: compatible type 'void (*)(TU)' specified here
// CHECK-NEXT: {{.*}}.c:22:42: error: type 'void (*)(TU)' in generic association compatible with previously specified type 'void (*)(int *)'
// CHECK-NEXT: {{.*}}.c:22:22: note: compatible type 'void (*)(int *)' specified here
// CHECK-NEXT: {{.*}}.c:23:43: error: type 'void (*)(int *)' in generic association compatible with previously specified type 'void (*)(int *)'
// CHECK-NEXT: {{.*}}.c:23:22: note: compatible type 'void (*)(int *)' specified here
// CHECK-NEXT: {{.*}}.c:24:19: error: type 'void (*)(int)' in generic association compatible with previously specified type 'void (*)(const int)'
// CHECK-NEXT: {{.*}}.c:23:63: note: compatible type 'void (*)(const int)' specified here
// CHECK-NEXT: {{.*}}.c:25:48: error: type 'void (*)(void (*)(void))' in generic association compatible with previously specified type 'void (*)(void (*)(void))'
// CHECK-NEXT: {{.*}}.c:25:22: note: compatible type 'void (*)(void (*)(void))' specified here
// CHECK-NEXT: {{.*}}.c:26:19: error: type 'void (*)(unsigned int)' in generic association compatible with previously specified type 'void (*)(enum E)'
// CHECK-NEXT: {{.*}}.c:25:77: note: compatible type 'void (*)(enum E)' specified here
// CHECK-NEXT: {{.*}}.c:27:37: error: type 'int (*)[]' in generic association compatible with previously specified type 'int (*)[3]'
// CHECK-NEXT: {{.*}}.c:27:22: note: compatible type 'int (*)[3]' specified here
// CHECK-NEXT: {{.*}}.c:27:66: error: type 'int (*)[3]' in generic association compatible with previously specified type 'int (*)[3]'
// CHECK-NEXT: {{.*}}.c:27:22: note: compatible type 'int (*)[3]' specified here
// CHECK-NEXT: {{.*}}.c:27:51: error: type 'int (*)[4]' in generic association compatible with previously specified type 'int (*)[]'
// CHECK-NEXT: {{.*}}.c:27:37: note: compatible type 'int (*)[]' specified here
// CHECK-NEXT: {{.*}}.c:27:66: error: type 'int (*)[3]' in generic association compatible with previously specified type 'int (*)[]'
// CHECK-NEXT: {{.*}}.c:27:37: note: compatible type 'int (*)[]' specified here
// CHECK-NEXT: {{.*}}.c:28:40: error: type 'void (*)()' in generic association compatible with previously specified type 'void (*)(int)'
// CHECK-NEXT: {{.*}}.c:28:22: note: compatible type 'void (*)(int)' specified here
// CHECK-NEXT: {{.*}}.c:28:74: error: type 'void (*)(int)' in generic association compatible with previously specified type 'void (*)(int)'
// CHECK-NEXT: {{.*}}.c:28:22: note: compatible type 'void (*)(int)' specified here
// CHECK-NEXT: {{.*}}.c:28:55: error: type 'void (*)(long)' in generic association compatible with previously specified type 'void (*)()'
// CHECK-NEXT: {{.*}}.c:28:40: note: compatible type 'void (*)()' specified here
// CHECK-NEXT: {{.*}}.c:28:74: error: type 'void (*)(int)' in generic association compatible with previously specified type 'void (*)()'
// CHECK-NEXT: {{.*}}.c:28:40: note: compatible type 'void (*)()' specified here
// CHECK-NEXT: {{.*}}.c:30:47: error: type 'void (*)(int (*)[])' in generic association compatible with previously specified type 'void (*)(int (*)[3])'
// CHECK-NEXT: {{.*}}.c:30:22: note: compatible type 'void (*)(int (*)[3])' specified here
// CHECK-NEXT: {{.*}}.c:30:71: error: type 'void (*)(int (*)[4])' in generic association compatible with previously specified type 'void (*)(int (*)[])'
// CHECK-NEXT: {{.*}}.c:30:47: note: compatible type 'void (*)(int (*)[])' specified here
// CHECK-NEXT: {{.*}}.c:31:44: error: type 'void (*)(void (*)(int))' in generic association compatible with previously specified type 'void (*)(void (*)())'
// CHECK-NEXT: {{.*}}.c:31:19: note: compatible type 'void (*)(void (*)())' specified here
// CHECK-NEXT: {{.*}}.c:32:44: error: type 'int (*(*)[2])()' in generic association compatible with previously specified type 'int (*(*)[])(int)'
// CHECK-NEXT: {{.*}}.c:32:22: note: compatible type 'int (*(*)[])(int)' specified here
// CHECK-NEXT: {{.*}}.c:32:64: error: type 'int (*(*)[3])(int)' in generic association compatible with previously specified type 'int (*(*)[])(int)'
// CHECK-NEXT: {{.*}}.c:32:22: note: compatible type 'int (*(*)[])(int)' specified here
// CHECK-NEXT: {{^}}END{{$}}
