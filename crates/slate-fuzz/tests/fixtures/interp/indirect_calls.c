// INTERP-ONLY

typedef int (*Unary)(int);
typedef int (*Binary)(int, int);

static int add_one(int x) { return x + 1; }
static int double_it(int x) { return x * 2; }
static int add(int a, int b) { return a + b; }
static int mul(int a, int b) { return a * b; }
static void do_nothing(void) {}

static Unary global_fn = add_one;
static Unary const global_const_fn = double_it;
static Binary op_table[2] = {add, mul};

struct Ops {
  Binary bin;
  Unary un;
};

static int apply_unary(Unary f, int x) { return f(x); }
static Unary pick_unary(int which) { return which ? double_it : add_one; }

int local_fn_ptr(void) {
  Unary fp = add_one;
  int a = fp(10);
  int b = (*fp)(20);
  int c = (**(&fp))(30);
  fp = &double_it;
  int d = fp(5);
  return a * 100000 + b * 1000 + c * 10 + d;
}

int global_and_table(void) {
  int a = global_fn(4);
  int b = global_const_fn(6);
  int c = op_table[0](3, 7);
  int d = op_table[1](3, 7);
  Binary local_table[2] = {mul, add};
  int e = local_table[0](4, 5);
  return a * 1000000 + b * 10000 + c * 100 + d + e * 10000000;
}

int struct_and_callbacks(void) {
  struct Ops ops = {mul, add_one};
  int a = ops.bin(6, 7);
  int b = ops.un(9);
  int c = apply_unary(pick_unary(1), 8);
  int d = apply_unary(pick_unary(0), 8);
  return a * 10000 + b * 100 + c * 1 + d * 10;
}

int uintptr_roundtrip(void) {
  __UINTPTR_TYPE__ raw = (__UINTPTR_TYPE__)double_it;
  Unary fp = (Unary)raw;
  return fp(21);
}

int fn_ptr_compare(void) {
  Unary fp = add_one;
  int a = (fp == add_one);
  int b = (fp != double_it);
  int c = (fp != (Unary)0);
  int d = ((Unary)0 == (Unary)0);
  return a * 1000 + b * 100 + c * 10 + d;
}

int atomic_fn_ptr(void) {
  _Atomic Unary fp = add_one;
  int a = __c11_atomic_load(&fp, __ATOMIC_SEQ_CST)(3);
  Unary exp = add_one;
  int ok = __c11_atomic_compare_exchange_strong(&fp, &exp, double_it,
                                                __ATOMIC_SEQ_CST,
                                                __ATOMIC_SEQ_CST);
  int b = __c11_atomic_load(&fp, __ATOMIC_SEQ_CST)(4);
  return a * 100 + ok * 10 + b;
}

int call_void_indirect(void) {
  void (*fp)(void) = do_nothing;
  fp();
  return 11;
}

static Unary self_fn = 0;
static int spin(int n) { return self_fn(n + 1); }

int indirect_infinite_recursion(void) {
  self_fn = spin;
  return self_fn(0);
}

int call_null_ub(void) {
  Unary fp = 0;
  return fp(1);
}

int call_data_ptr_ub(void) {
  int x = 0;
  Unary fp = (Unary)&x;
  return fp(1);
}

int call_bad_int_ub(void) {
  Unary fp = (Unary)(__UINTPTR_TYPE__)0x1234;
  return fp(1);
}

int call_offset_fn_ub(void) {
  Unary fp = (Unary)((char *)add_one + 1);
  return fp(1);
}

int call_offset_fn_int_ub(void) {
  Unary fp = (Unary)((__UINTPTR_TYPE__)add_one + 1);
  return fp(1);
}

int call_label_ub(void) {
target:
  ;
  Unary fp = (Unary)&&target;
  return fp(1);
}

int call_void_as_int_ub(void) {
  int (*fp)(void) = (int (*)(void))do_nothing;
  return fp();
}

// CHECK: @do_nothing: return void
// CHECK-NEXT: @local_fn_ptr: return i32 1121320
// CHECK-NEXT: @global_and_table: return i32 205121021
// CHECK-NEXT: @struct_and_callbacks: return i32 421106
// CHECK-NEXT: @uintptr_roundtrip: return i32 42
// CHECK-NEXT: @fn_ptr_compare: return i32 1111
// CHECK-NEXT: @atomic_fn_ptr: return i32 418
// CHECK-NEXT: @call_void_indirect: return i32 11
// CHECK-NEXT: @indirect_infinite_recursion: out of fuel
// CHECK-NEXT: @call_null_ub: ub null-deref in call<ptr<fn(i32) -> i32>> at line 95
// CHECK-NEXT: @call_data_ptr_ub: ub invalid-pointer in call<ptr<fn(i32) -> i32>> at line 101
// CHECK-NEXT: @call_bad_int_ub: ub invalid-pointer in call<ptr<fn(i32) -> i32>> at line 106
// CHECK-NEXT: @call_offset_fn_ub: ub pointer-overflow in ptr_offset<ptr<i8>> at line 110
// CHECK-NEXT: @call_offset_fn_int_ub: ub invalid-pointer in call<ptr<fn(i32) -> i32>> at line 116
// CHECK-NEXT: @call_label_ub: ub invalid-pointer in call<ptr<fn(i32) -> i32>> at line 123
// CHECK-NEXT: @call_void_as_int_ub: ub missing-return in call<i32> at line 128
