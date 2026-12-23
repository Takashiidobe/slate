// INTERP-ONLY
// INTERP-ARGS: --flavor=gcc -target x86_64-unknown-linux-gnu -ftrivial-auto-var-init=pattern
struct Mixed {
  char c;
  double d;
  int bits : 3;
  _Bool flag;
};
struct Mixed record(void) {
  struct Mixed m;
  return m;
}
union Storage {
  int bits : 3;
  short s;
  int i[2];
};
union Storage united(void) {
  union Storage u;
  return u;
}
struct Tail {
  long double x;
};
struct Tail extended(void) {
  struct Tail t;
  return t;
}

// CHECK: @record: return bytes[fe 00 00 00 00 00 00 00 fe fe fe fe fe fe fe fe 06 fe 00 00 00 00 00 00]
// CHECK-NEXT: @united: return bytes[fe fe fe fe fe fe fe fe]
// CHECK-NEXT: @extended: return bytes[fe fe fe fe fe fe fe fe fe fe 00 00 00 00 00 00]
