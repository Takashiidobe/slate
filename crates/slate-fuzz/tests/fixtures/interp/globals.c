int g_init = 10;
int g_zero;
extern int g_extern;
extern int g_target;
int *g_ptr_forward = &g_target;
int g_target = 55;
int g_arr[3] = {1, 2, 3};

struct S {
  int x;
  int y;
};

struct S g_struct = {4, 6};

int read_globals(void) {
  return g_init + g_zero + *g_ptr_forward + g_arr[2] + g_struct.x + g_struct.y;
}

static void bump_global(void) {
  g_init += 5;
}

int mutate_global_a(void) {
  bump_global();
  return g_init;
}

int mutate_global_b(void) {
  return g_init;
}

static int counter(void) {
  static int c = 1;
  c *= 2;
  return c;
}

int static_local(void) {
  int a = counter();
  int b = counter();
  int c = counter();
  return a + b + c;
}

int extern_global_unsupported(void) {
  return g_extern;
}

int string_literal_index(void) {
  const char *s = "hello";
  return s[1];
}

const int ro_global = 12;

int write_readonly_global(void) {
  int *p = (int *)&ro_global;
  *p = 99;
  return ro_global;
}

// CHECK: @read_globals: return i32 78
// CHECK-NEXT: @bump_global: return void
// CHECK-NEXT: @mutate_global_a: return i32 15
// CHECK-NEXT: @mutate_global_b: return i32 10
// CHECK-NEXT: @counter: return i32 2
// CHECK-NEXT: @static_local: return i32 14
// CHECK-NEXT: @extern_global_unsupported: unsupported: read of non-local %2
// CHECK-NEXT: @string_literal_index: return i32 101
// CHECK-NEXT: @write_readonly_global: ub readonly-write in store<i32> at line 59
