// INTERP-ONLY

int load_store_basic(void) {
  _Atomic int x = 10;
  int a = __c11_atomic_load(&x, __ATOMIC_SEQ_CST);
  __c11_atomic_store(&x, 25, __ATOMIC_RELEASE);
  int b = x;
  x = 42;
  int c = __c11_atomic_load(&x, __ATOMIC_ACQUIRE);
  __c11_atomic_init(&x, 7);
  int d = __c11_atomic_load(&x, __ATOMIC_RELAXED);
  return a * 100000 + b * 1000 + c * 10 + d;
}

int store_as_value(void) {
  _Atomic int x = 0, y = 0;
  int r = (x = 13) + (y = 29);
  return r * 100 + y;
}

int update_ops(void) {
  _Atomic int x = 5;
  int a = __c11_atomic_fetch_add(&x, 3, __ATOMIC_ACQ_REL);
  int b = __c11_atomic_fetch_sub(&x, 2, __ATOMIC_SEQ_CST);
  int c = __c11_atomic_fetch_or(&x, 8, __ATOMIC_RELAXED);
  int d = __c11_atomic_fetch_xor(&x, 3, __ATOMIC_RELAXED);
  int e = __c11_atomic_fetch_and(&x, 0x0f, __ATOMIC_RELAXED);
  int f = __c11_atomic_exchange(&x, 100, __ATOMIC_SEQ_CST);
  return a * 100000000 + b * 10000000 + c * 1000000 + d * 100000 + e * 1000 +
         f * 10 + (x - 99);
}

int compound_and_incdec(void) {
  _Atomic int x = 10;
  int a = x++;
  int b = ++x;
  int c = x--;
  int d = --x;
  int e = (x += 5);
  return a * 10000 + b * 1000 + c * 100 + d * 10 + e;
}

int gnu_atomic_builtins(void) {
  _Atomic int x = 0b1100;
  int a = __atomic_add_fetch(&x, 0b0011, __ATOMIC_SEQ_CST);
  int b = __atomic_fetch_nand(&x, 0b1010, __ATOMIC_SEQ_CST);
  int c = __atomic_load_n(&x, __ATOMIC_ACQUIRE);
  int d = __atomic_nand_fetch(&x, 0x0f, __ATOMIC_SEQ_CST);
  int e = __atomic_exchange_n(&x, 7, __ATOMIC_RELEASE);
  return a * 100000 + (b & 0xff) * 10000 + (c & 0xff) * 1000 +
         (d & 0xff) * 100 + (e & 0xff) * 10 + x;
}

int generic_load_store_exchange(void) {
  int x = 1;
  int val = 17;
  int out = 0;
  int prev = 0;
  __atomic_store(&x, &val, __ATOMIC_RELEASE);
  __atomic_load(&x, &out, __ATOMIC_ACQUIRE);
  int next = 23;
  __atomic_exchange(&x, &next, &prev, __ATOMIC_ACQ_REL);
  return out * 10000 + prev * 100 + x;
}

int test_and_set_clear(void) {
  unsigned char flag = 0;
  int a = __atomic_test_and_set(&flag, __ATOMIC_ACQUIRE);
  int b = __atomic_test_and_set(&flag, __ATOMIC_ACQUIRE);
  __atomic_clear(&flag, __ATOMIC_RELEASE);
  int c = __atomic_load_n(&flag, __ATOMIC_RELAXED);
  return a * 100 + b * 10 + c;
}

int sync_builtins(void) {
  int x = 4;
  int a = __sync_fetch_and_add(&x, 6);
  int b = __sync_add_and_fetch(&x, 5);
  int c = __sync_bool_compare_and_swap(&x, 15, 20);
  int d = __sync_bool_compare_and_swap(&x, 15, 99);
  int e = __sync_val_compare_and_swap(&x, 20, 30);
  int f = __sync_val_compare_and_swap(&x, 20, 40);
  int g = __sync_lock_test_and_set(&x, 1);
  __sync_synchronize();
  __sync_lock_release(&x);
  return a * 1000000 + b * 10000 + c * 1000 + d * 100 + e * 10 + (f - 30) + g +
         x;
}

int cmpxchg_writeback(void) {
  _Atomic int x = 42;
  int exp = 10;
  int ok1 = __c11_atomic_compare_exchange_strong(&x, &exp, 99, __ATOMIC_SEQ_CST,
                                                 __ATOMIC_SEQ_CST);
  int after1 = exp;
  int ok2 = __c11_atomic_compare_exchange_weak(&x, &exp, 77, __ATOMIC_ACQ_REL,
                                               __ATOMIC_ACQUIRE);
  int after2 = exp;
  return ok1 * 1000000 + after1 * 10000 + ok2 * 1000 + after2 * 10 + x;
}

int cmpxchg_n_and_scoped(void) {
  int x = 5;
  int exp = 5;
  int weak = 1;
  int ok1 =
      __atomic_compare_exchange_n(&x, &exp, 8, weak, __ATOMIC_SEQ_CST,
                                  __ATOMIC_RELAXED);
  int a = __scoped_atomic_fetch_add(&x, 2, __ATOMIC_ACQ_REL, 0);
  __scoped_atomic_thread_fence(__ATOMIC_SEQ_CST, 1);
  return ok1 * 100 + a * 10 + x;
}

static int side_log = 0;

static int dynamic_order(int tag, int order) {
  side_log = side_log * 10 + tag;
  return order;
}

int fences_and_dynamic_orders(void) {
  side_log = 0;
  _Atomic int x = 1;
  __c11_atomic_store(&x, 2, dynamic_order(1, __ATOMIC_RELEASE));
  int a = __c11_atomic_load(&x, dynamic_order(2, __ATOMIC_ACQUIRE));
  int b = __c11_atomic_fetch_add(&x, 3, dynamic_order(3, __ATOMIC_ACQ_REL));
  __c11_atomic_thread_fence(dynamic_order(4, __ATOMIC_SEQ_CST));
  __c11_atomic_signal_fence(dynamic_order(5, __ATOMIC_ACQUIRE));
  int exp = 5;
  int ok = __atomic_compare_exchange_n(
      &x, &exp, 9, dynamic_order(6, 0), dynamic_order(7, __ATOMIC_SEQ_CST),
      dynamic_order(8, __ATOMIC_RELAXED));
  return side_log + ok * 0 + a * 0 + b * 0 + (x - 9);
}

static _Atomic int target_for_order = 10;

static int mutating_order(void) {
  __c11_atomic_store(&target_for_order, 77, __ATOMIC_RELAXED);
  return __ATOMIC_SEQ_CST;
}

int dynamic_order_mutates_target(void) {
  __c11_atomic_store(&target_for_order, 10, __ATOMIC_RELAXED);
  int prev = __c11_atomic_fetch_add(&target_for_order, 3, mutating_order());
  return prev * 100 + __c11_atomic_load(&target_for_order, __ATOMIC_SEQ_CST);
}

int atomic_pointer(void) {
  int arr[4] = {10, 20, 30, 40};
  _Atomic(int *) p = &arr[0];
  int *old1 = __c11_atomic_fetch_add(&p, 2, __ATOMIC_SEQ_CST);
  int *old2 = __atomic_fetch_add(&p, sizeof(int), __ATOMIC_SEQ_CST);
  int *exp = &arr[3];
  int *next = &arr[1];
  int ok = __c11_atomic_compare_exchange_strong(&p, &exp, next,
                                                __ATOMIC_SEQ_CST,
                                                __ATOMIC_SEQ_CST);
  int *cur = __c11_atomic_load(&p, __ATOMIC_SEQ_CST);
  return (*old1) * 10000 + (*old2) * 100 + ok * 10 + *cur;
}

int atomic_float_cmpxchg_bits(void) {
  _Atomic float f = -0.0f;
  float exp = 0.0f;
  int ok_diff_zero = __c11_atomic_compare_exchange_strong(
      &f, &exp, 1.0f, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
  int ok_neg_zero = __c11_atomic_compare_exchange_strong(
      &f, &exp, 2.0f, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
  int r1 = ok_diff_zero * 10 + ok_neg_zero;
  float val = __c11_atomic_load(&f, __ATOMIC_SEQ_CST);
  return r1 * 10 + (int)val;
}

struct Quad {
  unsigned char a, b, c, d;
};

int atomic_struct_cmpxchg(void) {
  _Atomic struct Quad s = {1, 2, 3, 4};
  struct Quad exp = {1, 2, 3, 9};
  struct Quad desired = {5, 6, 7, 8};
  int ok1 = __c11_atomic_compare_exchange_strong(&s, &exp, desired,
                                                 __ATOMIC_SEQ_CST,
                                                 __ATOMIC_SEQ_CST);
  int back = exp.d;
  int ok2 = __c11_atomic_compare_exchange_strong(&s, &exp, desired,
                                                 __ATOMIC_SEQ_CST,
                                                 __ATOMIC_SEQ_CST);
  struct Quad out = __c11_atomic_load(&s, __ATOMIC_SEQ_CST);
  return ok1 * 1000 + back * 100 + ok2 * 10 + out.a;
}

int atomic_bool_fetch(void) {
  _Atomic _Bool b = 0;
  _Bool old1 = __atomic_fetch_add(&b, 1, __ATOMIC_SEQ_CST);
  _Bool old2 = __atomic_fetch_xor(&b, 1, __ATOMIC_SEQ_CST);
  return old1 * 100 + old2 * 10 + (int)__c11_atomic_load(&b, __ATOMIC_SEQ_CST);
}

int atomic_uninit_read_ub(void) {
  _Atomic int x;
  return __c11_atomic_load(&x, __ATOMIC_SEQ_CST);
}

int atomic_readonly_write_ub(void) {
  static const _Atomic int x = 5;
  __c11_atomic_store((_Atomic int *)&x, 9, __ATOMIC_SEQ_CST);
  return 0;
}

int atomic_null_deref_ub(void) {
  _Atomic int *p = (_Atomic int *)0;
  return __c11_atomic_load(p, __ATOMIC_SEQ_CST);
}

int atomic_cmpxchg_const_target_fail_ok(void) {
  static const _Atomic int x = 5;
  int exp = 6;
  int ok = __c11_atomic_compare_exchange_strong((_Atomic int *)&x, &exp, 9,
                                                __ATOMIC_SEQ_CST,
                                                __ATOMIC_SEQ_CST);
  return ok * 10 + exp;
}

int atomic_cmpxchg_const_target_success_ub(void) {
  static const _Atomic int x = 5;
  int exp = 5;
  return __c11_atomic_compare_exchange_strong((_Atomic int *)&x, &exp, 9,
                                              __ATOMIC_SEQ_CST,
                                              __ATOMIC_SEQ_CST);
}

int atomic_cmpxchg_const_expected_success_ok(void) {
  _Atomic int x = 5;
  static const int exp = 5;
  int ok = __c11_atomic_compare_exchange_strong(&x, (int *)&exp, 9,
                                                __ATOMIC_SEQ_CST,
                                                __ATOMIC_SEQ_CST);
  return ok * 10 + __c11_atomic_load(&x, __ATOMIC_SEQ_CST);
}

int atomic_cmpxchg_const_expected_fail_ub(void) {
  _Atomic int x = 5;
  static const int exp = 6;
  return __c11_atomic_compare_exchange_strong(&x, (int *)&exp, 9,
                                              __ATOMIC_SEQ_CST,
                                              __ATOMIC_SEQ_CST);
}

// CHECK: @load_store_basic: return i32 1025427
// CHECK-NEXT: @store_as_value: return i32 4229
// CHECK-NEXT: @update_ops: return i32 587413131
// CHECK-NEXT: @compound_and_incdec: return i32 113315
// CHECK-NEXT: @gnu_atomic_builtins: return i32 1922507
// CHECK-NEXT: @generic_load_store_exchange: return i32 171723
// CHECK-NEXT: @test_and_set_clear: return i32 10
// CHECK-NEXT: @sync_builtins: return i32 4151230
// CHECK-NEXT: @cmpxchg_writeback: return i32 421497
// CHECK-NEXT: @cmpxchg_n_and_scoped: return i32 190
// CHECK-NEXT: @fences_and_dynamic_orders: return i32 12345786
// CHECK-NEXT: @mutating_order: return i32 5
// CHECK-NEXT: @dynamic_order_mutates_target: return i32 7780
// CHECK-NEXT: @atomic_pointer: return i32 103030
// CHECK-NEXT: @atomic_float_cmpxchg_bits: return i32 12
// CHECK-NEXT: @atomic_struct_cmpxchg: return i32 415
// CHECK-NEXT: @atomic_bool_fetch: return i32 10
// CHECK-NEXT: @atomic_uninit_read_ub: ub uninitialized-read in read<i32> at line 203
// CHECK-NEXT: @atomic_readonly_write_ub: ub readonly-write in store<i32> at line 208
// CHECK-NEXT: @atomic_null_deref_ub: ub null-deref in deref<ptr<atomic i32>> at line 214
// CHECK-NEXT: @atomic_cmpxchg_const_target_fail_ok: return i32 5
// CHECK-NEXT: @atomic_cmpxchg_const_target_success_ub: ub readonly-write in compare_exchange<bool> at line 229
// CHECK-NEXT: @atomic_cmpxchg_const_expected_success_ok: return i32 19
// CHECK-NEXT: @atomic_cmpxchg_const_expected_fail_ub: ub readonly-write in cmpxchg-expected<ptr<i32>> at line 246
