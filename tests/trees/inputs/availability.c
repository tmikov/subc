// `deprecated` and `unavailable`, with a message and without one, on each kind of declaration; none
// of these is used, which would be an error for the second one.

// Functions, objects, parameters.
void f_plain(void) __attribute__((unavailable));
void f_text(void) __attribute__((unavailable("use another")));
__attribute__((unavailable("first"))) void f_first(void);
int o_plain __attribute__((unavailable)), o_none;
extern int o_text __attribute__((__unavailable__("gone")));
static int o_both __attribute__((unavailable("no"), deprecated("old")));
void parameters(
    int a __attribute__((unavailable)),
    int b __attribute__((unavailable("of a parameter"))),
    int c __attribute__((deprecated("old parameter")))) {
}

// Members, typedef names, enumerators.
struct Members {
  int plain __attribute__((unavailable));
  int text __attribute__((unavailable("of a member")));
  int bits : 3 __attribute__((unavailable("of a bit-field")));
  int old __attribute__((deprecated("old member")));
};
typedef int T_plain __attribute__((unavailable));
typedef int T_text __attribute__((unavailable("of a type")));
enum Constants {
  C_PLAIN __attribute__((unavailable)),
  C_TEXT __attribute__((unavailable("of a constant"))) = 3,
  C_OLD __attribute__((deprecated("old constant"))),
  C_NONE
};

// Structures, unions and enumerations: after the keyword, after the brace, several, declared alone.
struct __attribute__((unavailable)) S_plain {
  int m;
};
struct __attribute__((unavailable("of a structure"))) S_text {
  int m;
};
struct S_after {
  int m;
} __attribute__((unavailable("after the brace")));
union __attribute__((unavailable("one"), deprecated("two"))) U_several {
  int m;
} __attribute__((unavailable("three")));
enum __attribute__((unavailable("of an enumeration"))) E_text { E_TEXT };
enum E_after { E_AFTER } __attribute__((deprecated("old enumeration")));
struct __attribute__((unavailable("declared"))) S_declared;
struct __attribute__((deprecated)) S_old;
enum __attribute__((unavailable("fixed"))) E_fixed : int;

// What a declaration inherits is not written on it.
void f_text(void);
void f_text(void) __attribute__((unavailable("again")));
void f_later(void);
void f_later(void) __attribute__((unavailable("later")));
void f_later(void) {
}
extern int o_text;
typedef int T_text;
struct S_declared {
  int m;
};
struct S_declared;
struct S_old {
  int m;
} __attribute__((deprecated("the definition")));
struct S_text;
struct __attribute__((unavailable("once more"))) S_text;
enum E_fixed : int { E_FIXED };

// In a block, and on a label.
void in_block(void) {
  extern int o_text;
  int local __attribute__((unavailable("of a block")));
  typedef int T_local __attribute__((unavailable("a type of a block")));
  struct __attribute__((unavailable("a structure of a block"))) S_local {
    int m;
  };
  struct __attribute__((unavailable("only declared"))) S_text;
label:
  __attribute__((unavailable("of a label")));
  goto label;
}
void unavailable_body(void) __attribute__((unavailable("with a body"))) {
}
