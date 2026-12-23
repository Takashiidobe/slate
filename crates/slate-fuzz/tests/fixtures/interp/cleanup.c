// INTERP-ONLY
// INTERP-ARGS: --flavor=gcc -target x86_64-unknown-linux-gnu

static int seen;
static void note(int *p) {
  seen = seen * 10 + *p;
  *p = 99;
}
#define NOTED __attribute__((cleanup(note)))

int reverse_order(void) {
  seen = 0;
  {
    NOTED int x = 1;
    NOTED int y = 2;
    x = 3;
  }
  return seen;
}

static int returned(void) {
  NOTED int x = 1;
  return x;
}
int return_value_is_evaluated_first(void) {
  seen = 0;
  return returned() * 10 + seen;
}

int loop_exits(void) {
  seen = 0;
  for (int i = 1; i < 5; i++) {
    NOTED int x = i;
    if (i == 2)
      continue;
    if (i == 3)
      break;
  }
  return seen;
}

int backward_goto(void) {
  seen = 0;
  int n = 0;
  NOTED int outer = 7;
again:;
  NOTED int x = ++n;
  if (n < 3)
    goto again;
  return seen;
}

int goto_out_of_scopes(void) {
  seen = 0;
  {
    NOTED int x = 1;
    {
      NOTED int y = 2;
      goto out;
    }
  }
out:
  return seen;
}

int statement_expression(void) {
  seen = 0;
  int v = ({
    NOTED int x = 5;
    x;
  });
  return v * 100 + seen;
}

static int depth(int n) {
  NOTED int x = n;
  if (n)
    depth(n - 1);
  return seen;
}
int recursion(void) {
  seen = 0;
  depth(3);
  return seen;
}

int skipped_declaration(void) {
  seen = 0;
  int k = 2;
  switch (k) {
  case 1:;
    NOTED int y = 2;
    break;
  default:
    y = 4;
  }
  return seen;
}

static void divide(int *p) { *p = 1 / *p; }
int undefined_cleanup(void) {
  __attribute__((cleanup(divide))) int zero = 0;
  return 1;
}

// CHECK: @reverse_order: return i32 23
// CHECK-NEXT: @returned: return i32 1
// CHECK-NEXT: @return_value_is_evaluated_first: return i32 11
// CHECK-NEXT: @loop_exits: return i32 123
// CHECK-NEXT: @backward_goto: return i32 12
// CHECK-NEXT: @goto_out_of_scopes: return i32 21
// CHECK-NEXT: @statement_expression: return i32 505
// CHECK-NEXT: @recursion: return i32 123
// CHECK-NEXT: @skipped_declaration: return i32 4
// CHECK-NEXT: @undefined_cleanup: ub division-by-zero in div<i32> at line 100
