// Integer, floating and character constants, string literals and enumeration constants.

// The type of a constant is the first of its list that has the value: at the limits of each, with
// each suffix, in each base.
void integers(void) {
  0;
  1;
  2147483647;
  2147483648;
  4294967295;
  4294967296;
  9223372036854775807;
  0x7fffffff;
  0x80000000;
  0xffffffffffffffff;
  1u;
  1U;
  1l;
  1L;
  1ul;
  1LU;
  1ll;
  1LL;
  1ull;
  1LLU;
  017;
  0b101;
  0xffffffffffffffffull;
  4294967296u;
  9223372036854775807ll;
}

// Values at the limits of the formats, that need rounding, and in hexadecimal.
void floats(void) {
  0.0;
  1.0;
  -0.0;
  0.1;
  1.5f;
  0.1f;
  0.1l;
  1e100;
  1e-100;
  1e308;
  4.9e-324;
  1e-45f;
  3.4028235e38f;
  1.7976931348623157e308;
  0x1p3;
  0x1.8p-1;
  0x1p-1074;
  0x1.fffffep127f;
  123456789.0;
  1e16;
  1e17;
  1e22;
  1e23;
  3.14159265358979323846264338327950288L;
  1e4000L;
  1e-4940L;
  100.0;
  1000000.0;
  0x1.123456789abcdp+7;
  1.0L;
  16777217.0f;
  0.30000000000000004;
}

// Character constants, those of several characters and those with a prefix too.
void characters(void) {
  'a';
  '\0';
  '\n';
  '\'';
  '\\';
  '\xff';
  '\377';
  'ab';
  'abcd';
  L'a';
  L'\xffffffff';
  u'a';
  U'a';
  u'\u20ac';
  L'\u20ac';
  U'\U0001F600';
  '"';
}

// String literals: escapes, NULs, bytes that are no ASCII, joined ones, each prefix.
void strings(void) {
  "";
  "a";
  "a\0b";
  "\0";
  "a"
  "b";
  "\"quoted\"";
  "\\";
  "\a\b\f\n\r\t\v";
  "\x01\x7f\x80\xff";
  "\1"
  "2";
  "\x1"
  "f";
  "é";
  "\u20ac";
  "?"
  "?/";
  L"wide";
  L"\0a\0";
  L"\x12345678"
  L"a";
  L"\u20ac";
  L"é";
  L"\xffff";
  u"u16\u20ac\U0001F600";
  u"\xd800";
  u"\xffff";
  U"u32\U0001F600";
  U"\xffffffff";
  u8"é";
  L"a"
  "b";
  u"a\nb";
  L"\x80";
  L"\xff";
  "tab	raw";
  "$@`";
  "\x7f"
  "1";
  "\0"
  "12";
  "%s\n";
}

// Enumeration constants, of enumerations with constants outside of `int` too.
enum E { A, B = 5, C = -1 };
enum U { UA = 0xffffffffu };
enum L { LA = 1, LB = 0x100000000 };
void enumerators(void) {
  A;
  B;
  C;
  UA;
  LA;
  LB;
  enum { LOCAL = 7 };
  LOCAL;
}
