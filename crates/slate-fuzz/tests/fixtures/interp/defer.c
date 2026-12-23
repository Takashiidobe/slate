// INTERP-ONLY
// INTERP-ARGS: -fdefer-ts -target x86_64-unknown-linux-gnu
#include <stddefer.h>

static int seen;
static void note(int n) { seen = seen * 10 + n; }

int reverse_order(void) {
  seen = 0;
  {
    int x = 1;
    defer note(x);
    defer {
      int y = 2;
      note(y);
    }
    x = 3;
  }
  return seen;
}

static int returned(void) {
  int x = 1;
  defer {
    x = 9;
    note(x);
  }
  return x;
}
int return_value_is_evaluated_first(void) {
  seen = 0;
  return returned() * 10 + seen;
}

int loop_exits(void) {
  seen = 0;
  for (int i = 1; i < 5; i++) {
    defer note(i);
    if (i == 2)
      continue;
    if (i == 3)
      break;
  }
  return seen;
}

int not_reached(void) {
  seen = 0;
  for (int i = 1; i < 4; i++) {
    if (i == 2)
      continue;
    defer note(i);
  }
  return seen;
}

int nested(void) {
  seen = 0;
  {
    defer {
      defer note(3);
      defer for (int i = 0; i < 5; i++) {
        if (i == 1)
          break;
        note(2);
      }
      note(1);
    }
    note(4);
  }
  return seen;
}

int backward_goto(void) {
  seen = 0;
  int n = 0;
again:;
  n++;
  defer note(n);
  if (n < 3)
    goto again;
  return seen;
}

// CHECK: @reverse_order: return i32 23
// CHECK-NEXT: @returned: return i32 1
// CHECK-NEXT: @return_value_is_evaluated_first: return i32 19
// CHECK-NEXT: @loop_exits: return i32 123
// CHECK-NEXT: @not_reached: return i32 13
// CHECK-NEXT: @nested: return i32 4123
// CHECK-NEXT: @backward_goto: return i32 12
