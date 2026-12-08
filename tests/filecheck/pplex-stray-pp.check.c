// RUN: timeout 10 %subc -E %s | %filecheck %s

// Stray characters pass through the preprocessor unchanged.
// clang-format off

a @ b $ c ` \ é;
// CHECK: a @ b $ c ` \ é;
