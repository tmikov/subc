/// \file test_ident_table.c
/// Unit tests for the identifier table of the compiler proper and the keywords.

#include "IdentTable.h"

#include "PPFixture.h"
#include "test_common.h"

#include <string.h>

/// A spelling and the keyword it must give.
typedef struct KeywordRow {
  /// The spelling.
  const char *spelling;
  /// The keyword of the spelling.
  Keyword keyword;
  /// The keyword it stands for.
  Keyword canonical;
} KeywordRow;

/// Every keyword, written out independently of c-kw.def.
static const KeywordRow kKeywordRows[] = {
    // C11 6.4.1.
    {"auto", KW_auto, KW_auto},
    {"break", KW_break, KW_break},
    {"case", KW_case, KW_case},
    {"char", KW_char, KW_char},
    {"const", KW_const, KW_const},
    {"continue", KW_continue, KW_continue},
    {"default", KW_default, KW_default},
    {"do", KW_do, KW_do},
    {"double", KW_double, KW_double},
    {"else", KW_else, KW_else},
    {"enum", KW_enum, KW_enum},
    {"extern", KW_extern, KW_extern},
    {"float", KW_float, KW_float},
    {"for", KW_for, KW_for},
    {"goto", KW_goto, KW_goto},
    {"if", KW_if, KW_if},
    {"inline", KW_inline, KW_inline},
    {"int", KW_int, KW_int},
    {"long", KW_long, KW_long},
    {"register", KW_register, KW_register},
    {"restrict", KW_restrict, KW_restrict},
    {"return", KW_return, KW_return},
    {"short", KW_short, KW_short},
    {"signed", KW_signed, KW_signed},
    {"sizeof", KW_sizeof, KW_sizeof},
    {"static", KW_static, KW_static},
    {"struct", KW_struct, KW_struct},
    {"switch", KW_switch, KW_switch},
    {"typedef", KW_typedef, KW_typedef},
    {"union", KW_union, KW_union},
    {"unsigned", KW_unsigned, KW_unsigned},
    {"void", KW_void, KW_void},
    {"volatile", KW_volatile, KW_volatile},
    {"while", KW_while, KW_while},
    {"_Alignas", KW__Alignas, KW__Alignas},
    {"_Alignof", KW__Alignof, KW__Alignof},
    {"_Atomic", KW__Atomic, KW__Atomic},
    {"_Bool", KW__Bool, KW__Bool},
    {"_Complex", KW__Complex, KW__Complex},
    {"_Generic", KW__Generic, KW__Generic},
    {"_Imaginary", KW__Imaginary, KW__Imaginary},
    {"_Noreturn", KW__Noreturn, KW__Noreturn},
    {"_Static_assert", KW__Static_assert, KW__Static_assert},
    {"_Thread_local", KW__Thread_local, KW__Thread_local},
    // Alternative spellings of C11 keywords.
    {"__inline", KW___inline, KW_inline},
    {"__inline__", KW___inline__, KW_inline},
    {"__restrict", KW___restrict, KW_restrict},
    {"__restrict__", KW___restrict__, KW_restrict},
    {"__const", KW___const, KW_const},
    {"__const__", KW___const__, KW_const},
    {"__signed", KW___signed, KW_signed},
    {"__signed__", KW___signed__, KW_signed},
    {"__volatile", KW___volatile, KW_volatile},
    {"__volatile__", KW___volatile__, KW_volatile},
    {"__alignof", KW___alignof, KW__Alignof},
    {"__alignof__", KW___alignof__, KW__Alignof},
    // GNU keywords.
    {"__attribute", KW___attribute, KW___attribute__},
    {"__attribute__", KW___attribute__, KW___attribute__},
    {"__asm", KW___asm, KW___asm__},
    {"__asm__", KW___asm__, KW___asm__},
    {"__extension__", KW___extension__, KW___extension__},
    {"__auto_type", KW___auto_type, KW___auto_type},
    {"__thread", KW___thread, KW___thread},
    {"__real", KW___real, KW___real__},
    {"__real__", KW___real__, KW___real__},
    {"__imag", KW___imag, KW___imag__},
    {"__imag__", KW___imag__, KW___imag__},
    {"__typeof", KW___typeof, KW___typeof__},
    {"__typeof__", KW___typeof__, KW___typeof__},
    {"__int128", KW___int128, KW___int128},
    {"__builtin_va_arg", KW___builtin_va_arg, KW___builtin_va_arg},
    {"__builtin_offsetof", KW___builtin_offsetof, KW___builtin_offsetof},
    {"__builtin_types_compatible_p",
     KW___builtin_types_compatible_p,
     KW___builtin_types_compatible_p},
    {"__builtin_choose_expr", KW___builtin_choose_expr, KW___builtin_choose_expr},
    {"__func__", KW___func__, KW___func__},
    {"__FUNCTION__", KW___FUNCTION__, KW___FUNCTION__},
    {"__PRETTY_FUNCTION__", KW___PRETTY_FUNCTION__, KW___PRETTY_FUNCTION__},
    {"_Float16", KW__Float16, KW__Float16},
};

/// Identifiers that look like keywords but are not.
static const char *const kNotKeywords[] = {
    "typeof",
    "asm",
    "__builtin_va_list",
    "__int128_t",
    "__uint128_t",
    "__alignas",
    "Inline",
    "__inline_",
};

/// A string table with its allocator.
typedef struct Strings {
  /// Holds the strings and the records.
  BumpAlloc alloc;
  /// The strings.
  StringTable table;
} Strings;

/// Initialize \p s.
static void Strings_init(Strings *s) {
  BumpAlloc_init(&s->alloc, 1024, 64 * 1024, 4096);
  StringTable_init(&s->table, &s->alloc);
}

/// Release \p s.
static void Strings_done(Strings *s) {
  StringTable_done(&s->table);
  BumpAlloc_done(&s->alloc);
}

/// \return the string \p text of \p s.
static const UniqString *str(Strings *s, const char *text) {
  return StringTable_getString(&s->table, StringRef_fromCString(text));
}

/// Every keyword's spelling gives its keyword, the keyword it stands for (also recorded in its
/// Ident) and its spelling back;
/// there is no keyword beyond those; the identifiers that are not keywords give KW_NONE.
static void testKeywords(void) {
  Strings s;
  Strings_init(&s);
  IdentTable table;
  IdentTable_init(&table, &s.table, &s.alloc);

  size_t count = sizeof(kKeywordRows) / sizeof(kKeywordRows[0]);
  TEST_ASSERT_INT_EQ(count, (size_t)(KW_NUM_KEYWORDS - 1), "There is no other keyword");
  for (size_t i = 0; i < count; ++i) {
    const KeywordRow *row = &kKeywordRows[i];
    const UniqString *name = str(&s, row->spelling);
    Ident *ident = IdentTable_get(&table, name);
    if (ident->keyword != row->keyword || Keyword_canonical(row->keyword) != row->canonical ||
        ident->canonical != row->canonical ||
        strcmp(Keyword_spelling(row->keyword), row->spelling) != 0) {
      printf(
          "  keyword %s: got %d, canonical %d, recorded canonical %d, spelling %s\n",
          row->spelling,
          (int)ident->keyword,
          (int)Keyword_canonical(row->keyword),
          (int)ident->canonical,
          Keyword_spelling(row->keyword));
      TEST_FAIL("a keyword gives a wrong value");
    }
    TEST_ASSERT(ident->name == name, "The record names its identifier");
    TEST_ASSERT(
        ident->ordinary == NULL && ident->tag == NULL && ident->label == NULL,
        "A keyword has no declarations");
  }
  TEST_ASSERT(Keyword_canonical(KW_NONE) == KW_NONE, "KW_NONE stands for itself");

  for (size_t i = 0; i < sizeof(kNotKeywords) / sizeof(kNotKeywords[0]); ++i) {
    Ident *ident = IdentTable_get(&table, str(&s, kNotKeywords[i]));
    if (ident->keyword != KW_NONE || ident->canonical != KW_NONE) {
      printf(
          "  %s gives %d, canonical %d\n",
          kNotKeywords[i],
          (int)ident->keyword,
          (int)ident->canonical);
      TEST_FAIL("an identifier that is not a keyword gives a keyword");
    }
  }

  IdentTable_done(&table);
  Strings_done(&s);
  TEST_PASS();
}

/// An ordinary identifier gives KW_NONE and the same record on every call.
static void testOrdinaryIdentifier(void) {
  Strings s;
  Strings_init(&s);
  IdentTable table;
  IdentTable_init(&table, &s.table, &s.alloc);

  const UniqString *foo = str(&s, "foo");
  TEST_ASSERT(foo->userData[IDENT_TABLE_SLOT] == NULL, "No record before the first use");
  Ident *ident = IdentTable_get(&table, foo);
  TEST_ASSERT(ident != NULL, "A record is made on first use");
  TEST_ASSERT(ident->name == foo, "The record names its identifier");
  TEST_ASSERT(ident->keyword == KW_NONE, "An ordinary identifier is no keyword");
  TEST_ASSERT(
      ident->ordinary == NULL && ident->tag == NULL && ident->label == NULL,
      "A new record has no declarations");
  TEST_ASSERT(foo->userData[IDENT_TABLE_SLOT] == ident, "The string leads to its record");
  TEST_ASSERT(IdentTable_get(&table, foo) == ident, "The same record on the second call");
  TEST_ASSERT(IdentTable_get(&table, str(&s, "foo")) == ident, "The same record on every call");

  Ident *bar = IdentTable_get(&table, str(&s, "bar"));
  TEST_ASSERT(bar != ident && bar->keyword == KW_NONE, "Another identifier, another record");

  IdentTable_done(&table);
  Strings_done(&s);
  TEST_PASS();
}

/// Two tables over two string tables, alive at once, give each identifier two distinct records,
/// and neither sees the other's.
static void testTwoTables(void) {
  Strings s1, s2;
  Strings_init(&s1);
  Strings_init(&s2);
  IdentTable t1, t2;
  IdentTable_init(&t1, &s1.table, &s1.alloc);
  IdentTable_init(&t2, &s2.table, &s2.alloc);

  Ident *foo1 = IdentTable_get(&t1, str(&s1, "foo"));
  Ident *foo2 = IdentTable_get(&t2, str(&s2, "foo"));
  TEST_ASSERT(foo1 != foo2, "Each table makes its own record");
  TEST_ASSERT(foo1->name == str(&s1, "foo"), "The first record names the first table's string");
  TEST_ASSERT(foo2->name == str(&s2, "foo"), "The second record names the second table's string");

  Ident *int1 = IdentTable_get(&t1, str(&s1, "int"));
  Ident *int2 = IdentTable_get(&t2, str(&s2, "int"));
  TEST_ASSERT(int1 != int2, "Each table has its own keyword records");
  TEST_ASSERT(int1->keyword == KW_int && int2->keyword == KW_int, "Both know the keyword");

  // A record made in one table is not seen by the other.
  Ident *only1 = IdentTable_get(&t1, str(&s1, "only1"));
  TEST_ASSERT(only1->keyword == KW_NONE, "An ordinary identifier");
  TEST_ASSERT(
      str(&s2, "only1")->userData[IDENT_TABLE_SLOT] == NULL, "The other table has no record of it");
  Ident *only1In2 = IdentTable_get(&t2, str(&s2, "only1"));
  TEST_ASSERT(only1In2 != only1 && only1In2->name == str(&s2, "only1"), "It makes its own");

  // Ending one leaves the other's records in place.
  IdentTable_done(&t1);
  TEST_ASSERT(str(&s1, "foo")->userData[IDENT_TABLE_SLOT] == NULL, "The first table is done");
  TEST_ASSERT(str(&s2, "foo")->userData[IDENT_TABLE_SLOT] == foo2, "The second one is not");
  TEST_ASSERT(IdentTable_get(&t2, str(&s2, "foo")) == foo2, "It still finds its record");

  IdentTable_done(&t2);
  Strings_done(&s2);
  Strings_done(&s1);
  TEST_PASS();
}

/// A table and a preprocessor over one string table coexist: the macro definition of a name and
/// its record are in two slots.
static void testWithPreprocessor(void) {
  PPFixture f;
  PPFixture_init(&f, "#define foo 1\nfoo bar\n");
  IdentTable table;
  IdentTable_init(&table, &f.idents, &f.alloc);

  const UniqString *foo = StringTable_getString(&f.idents, StringRef_fromCString("foo"));
  Ident *ident = IdentTable_get(&table, foo);
  PPFixture_expectRest(&f, "1 bar $", "", NULL);
  TEST_ASSERT(foo->userData[PP_IDENT_SLOT] != NULL, "The preprocessor holds the definition");
  TEST_ASSERT(foo->userData[IDENT_TABLE_SLOT] == ident, "The record is kept beside it");
  TEST_ASSERT(IdentTable_get(&table, foo) == ident, "The same record after the definition");

  IdentTable_done(&table);
  TEST_ASSERT(foo->userData[IDENT_TABLE_SLOT] == NULL, "The record is gone");
  TEST_ASSERT(foo->userData[PP_IDENT_SLOT] != NULL, "The definition is still there");

  PPFixture_done(&f);
  TEST_PASS();
}

/// PP_done() takes the macro definitions out of slot PP_IDENT_SLOT and leaves the records of an
/// identifier table in slot IDENT_TABLE_SLOT alone.
static void testPreprocessorDone(void) {
  PPFixture f;
  PPFixture_init(&f, "#define foo 1\n#define while 2\nfoo while\n");
  IdentTable table;
  IdentTable_init(&table, &f.idents, &f.alloc);
  const UniqString *foo = StringTable_getString(&f.idents, StringRef_fromCString("foo"));
  const UniqString *kw = StringTable_getString(&f.idents, StringRef_fromCString("while"));
  Ident *fooIdent = IdentTable_get(&table, foo);
  Ident *kwIdent = IdentTable_get(&table, kw);
  PPFixture_expectRest(&f, "1 2 $", "", NULL);

  PPFixture_donePreprocessor(&f);
  TEST_ASSERT(foo->userData[PP_IDENT_SLOT] == NULL, "The definition of foo is gone");
  TEST_ASSERT(kw->userData[PP_IDENT_SLOT] == NULL, "The definition of while is gone");
  TEST_ASSERT(foo->userData[IDENT_TABLE_SLOT] == fooIdent, "The record of foo is kept");
  TEST_ASSERT(kw->userData[IDENT_TABLE_SLOT] == kwIdent, "The record of while is kept");
  TEST_ASSERT(IdentTable_get(&table, kw)->keyword == KW_while, "It is still the keyword");

  IdentTable_done(&table);
  PPFixture_done(&f);
  TEST_PASS();
}

/// After IdentTable_done() the slot of every string that had a record is NULL and the claim is
/// released, so that a new table may be made over the same strings.
static void testDone(void) {
  Strings s;
  Strings_init(&s);
  IdentTable table;
  IdentTable_init(&table, &s.table, &s.alloc);

  const char *const names[] = {"foo", "bar", "baz"};
  for (size_t i = 0; i < 3; ++i)
    IdentTable_get(&table, str(&s, names[i]));
  const UniqString *noRecord = str(&s, "noRecord");

  IdentTable_done(&table);
  for (size_t i = 0; i < 3; ++i)
    TEST_ASSERT(str(&s, names[i])->userData[IDENT_TABLE_SLOT] == NULL, "A record is cleared");
  for (size_t i = 0; i < sizeof(kKeywordRows) / sizeof(kKeywordRows[0]); ++i) {
    TEST_ASSERT(
        str(&s, kKeywordRows[i].spelling)->userData[IDENT_TABLE_SLOT] == NULL,
        "The record of a keyword is cleared");
  }
  TEST_ASSERT(noRecord->userData[IDENT_TABLE_SLOT] == NULL, "A string without a record too");

  // The claim is released: a new table may claim the slot, and it starts afresh.
  IdentTable_init(&table, &s.table, &s.alloc);
  Ident *foo = IdentTable_get(&table, str(&s, "foo"));
  TEST_ASSERT(foo->keyword == KW_NONE && foo->name == str(&s, "foo"), "A new record");
  TEST_ASSERT(IdentTable_get(&table, str(&s, "while"))->keyword == KW_while, "Keywords again");
  IdentTable_done(&table);

  // The slot is free for another client.
  int client = 0;
  StringTable_claimUserData(&s.table, IDENT_TABLE_SLOT, &client);
  StringTable_releaseUserData(&s.table, IDENT_TABLE_SLOT, &client);

  Strings_done(&s);
  TEST_PASS();
}

/// A second table over a string table whose slot a first table holds asserts.
static void testSecondClaim(void) {
#ifndef NDEBUG
  Strings s;
  Strings_init(&s);
  IdentTable t1, t2;
  IdentTable_init(&t1, &s.table, &s.alloc);
  TEST_ASSERT_ABORTS_WITH(
      IdentTable_init(&t2, &s.table, &s.alloc),
      "the user data of the table is claimed already",
      "A second table over the same strings should assert");
  IdentTable_done(&t1);
  Strings_done(&s);
#endif
  TEST_PASS();
}

int test_ident_table_main(void) {
  testKeywords();
  testOrdinaryIdentifier();
  testTwoTables();
  testWithPreprocessor();
  testPreprocessorDone();
  testDone();
  testSecondClaim();
  return 0;
}
