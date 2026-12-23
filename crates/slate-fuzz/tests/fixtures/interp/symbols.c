// INTERP-ONLY
// INTERP-ARGS: --flavor=gcc -target x86_64-unknown-linux-gnu

int target = 7;
extern int object_alias __attribute__((alias("target")));
int *through_initializer = &object_alias;
int write_through_alias(void) {
  object_alias = 9;
  return target + (&object_alias == &target) + *through_initializer;
}

static int real(int x) { return x + 1; }
int function_alias(int) __attribute__((alias("real")));
int alias_of_alias(int) __attribute__((alias("function_alias")));
int call_alias(void) {
  int (*p)(int) = alias_of_alias;
  return alias_of_alias(1) * 10 + p(2);
}

static int by_reference(int) __attribute__((weakref("real")));
int call_weakref(void) { return by_reference(5); }

int renamed_definition(void) __asm__("other_symbol");
int renamed_definition(void) { return 11; }
extern int uses_symbol(void) __asm__("other_symbol");
int call_by_symbol(void) { return uses_symbol(); }

extern int weak_object __attribute__((weak));
extern int weak_function(void) __attribute__((weak));
int weak_is_null(void) {
  return (&weak_object ? weak_object : 4) + (weak_function ? weak_function() : 6);
}
int read_undefined_weak(void) { return weak_object; }
int call_undefined_weak(void) { return weak_function(); }

int __attribute__((weak)) weak_definition(void) { return 3; }
int call_weak_definition(void) { return weak_definition ? weak_definition() : 0; }

static int fast(int x) { return x * 2; }
static int (*choose(void))(int) { return fast; }
int dispatched(int) __attribute__((ifunc("choose")));
int call_ifunc(void) {
  int (*p)(int) = dispatched;
  return dispatched(4) + p(1);
}

static int order;
__attribute__((constructor)) static void last(void) { order = order * 10 + 2; }
__attribute__((constructor(200))) static void first(void) { order = 1; }
int constructors_ran(void) { return order; }

// CHECK: @write_through_alias: return i32 19
// CHECK-NEXT: @call_alias: return i32 23
// CHECK-NEXT: @call_weakref: return i32 6
// CHECK-NEXT: @renamed_definition: return i32 11
// CHECK-NEXT: @call_by_symbol: return i32 11
// CHECK-NEXT: @weak_is_null: return i32 10
// CHECK-NEXT: @read_undefined_weak: ub null-deref in weak symbol
// CHECK-NEXT: @call_undefined_weak: ub null-deref in call<i32> at line 34
// CHECK-NEXT: @weak_definition: return i32 3
// CHECK-NEXT: @call_weak_definition: return i32 3
// CHECK-NEXT: @choose: return ptr({{.*}})
// CHECK-NEXT: @call_ifunc: return i32 10
// CHECK-NEXT: @last: return void
// CHECK-NEXT: @first: return void
// CHECK-NEXT: @constructors_ran: return i32 12
