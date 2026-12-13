// RUN: printf '#define A (\r )\nA\n' > %t && %subc -E %t | %filecheck %s

// White space in a replacement list that starts with a carriage return is printed as one space.
// CHECK: {{^}}( ){{$}}
