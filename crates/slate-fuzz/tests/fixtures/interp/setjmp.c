// INTERP-ONLY
// INTERP-ARGS: -target x86_64-unknown-linux-gnu
#include <setjmp.h>

static jmp_buf env;
static int count;
static void jump(int value) { longjmp(env, value); }
static int nested(int n) { return n ? nested(n - 1) + 1 : (jump(7), 0); }

int in_if(void) {
  if (setjmp(env) == 0) {
    nested(3);
    return 1;
  }
  return 2;
}
int in_switch(void) {
  volatile int r = 0;
  switch (setjmp(env)) {
  case 0:
    r = 1;
    jump(5);
  case 5:
    r = r * 10 + 2;
    jump(9);
  default:
    return r * 10 + 3;
  }
}
int in_initializer(void) {
  int r = setjmp(env);
  if (r < 4)
    jump(r + 1);
  return r;
}
int in_assignment(void) {
  int r = 9;
  r = setjmp(env);
  if (!r)
    jump(0);
  return r;
}
int in_while(void) {
  volatile int sum = 0;
  int r;
  while ((r = setjmp(env)) < 3) {
    sum += 10;
    jump(r + 1);
  }
  return sum + r;
}
int in_for(void) {
  volatile int sum = 0;
  for (int i = 5; setjmp(env) < 3; i++) {
    sum += i;
    if (sum > 11)
      jump(3);
  }
  return sum;
}
int in_do_while(void) {
  volatile int n = 0;
  do {
    n++;
    if (n == 2)
      jump(4);
  } while (setjmp(env) != 4);
  return n;
}
int in_loop_body(void) {
  volatile int seen = 0;
  for (int i = 0; i < 3; i++) {
    if (setjmp(env)) {
      seen = seen * 10 + i;
      continue;
    }
    jump(1);
  }
  return seen;
}
int after_leaving_the_block(void) {
  volatile int n = 0;
  {
    if (setjmp(env))
      n += 10;
    else
      n += 1;
  }
  if (n < 30)
    jump(1);
  return n;
}
int unchanged_local(void) {
  int kept = 6;
  if (setjmp(env))
    return kept;
  jump(1);
  return 0;
}
int rearmed(void) {
  jmp_buf outer;
  volatile int r = 0;
  if (setjmp(outer) == 0) {
    if (setjmp(env) == 0)
      jump(1);
    r = 1;
    longjmp(outer, 1);
  }
  return r * 10 + 2;
}
int static_changes_survive(void) {
  count = 0;
  int r = setjmp(env);
  count++;
  if (count < 5)
    jump(count);
  return count * 10 + r;
}
int ignores_deferred_expression(void) {
  volatile int calls = 0;
  int r = 0;
  if (setjmp(env) ? (r = 4) : (calls++, jump(1), 0))
    return r + calls;
  return 0;
}
static __attribute__((noinline)) void builtin_jump(void **buffer) { __builtin_longjmp(buffer, 1); }
int builtins(void) {
  void *buffer[5];
  if (__builtin_setjmp(buffer))
    return 4;
  builtin_jump(buffer);
  return 5;
}

int changed_local(void) {
  int changed = 6;
  if (setjmp(env))
    return changed;
  changed = 7;
  jump(1);
  return 0;
}
static void arm(void) { (void)setjmp(env); }
int frame_has_returned(void) {
  arm();
  jump(1);
  return 0;
}
int never_armed(void) {
  jmp_buf fresh;
  longjmp(fresh, 1);
}
static int bump(void) { return ++count; }
int effect_before_the_call(void) {
  count = 0;
  if (bump() + setjmp(env) < 3)
    jump(2);
  return count;
}

// CHECK: @in_if: return i32 2
// CHECK-NEXT: @in_switch: return i32 123
// CHECK-NEXT: @in_initializer: return i32 4
// CHECK-NEXT: @in_assignment: return i32 1
// CHECK-NEXT: @in_while: return i32 33
// CHECK-NEXT: @in_for: return i32 18
// CHECK-NEXT: @in_do_while: return i32 2
// CHECK-NEXT: @in_loop_body: return i32 12
// CHECK-NEXT: @after_leaving_the_block: return i32 31
// CHECK-NEXT: @unchanged_local: return i32 6
// CHECK-NEXT: @rearmed: return i32 12
// CHECK-NEXT: @static_changes_survive: return i32 54
// CHECK-NEXT: @ignores_deferred_expression: return i32 5
// CHECK-NEXT: @builtins: return i32 4
// CHECK-NEXT: @changed_local: ub uninitialized-read in read<i32> at line 138
// CHECK-NEXT: @arm: return void
// CHECK-NEXT: @frame_has_returned: ub invalid-jump in longjmp<void> at line 7
// CHECK-NEXT: @never_armed: ub invalid-jump in longjmp<void> at line 151
// CHECK-NEXT: @bump: return i32 1
// CHECK-NEXT: @effect_before_the_call: unsupported: longjmp into the middle of an expression with effects
