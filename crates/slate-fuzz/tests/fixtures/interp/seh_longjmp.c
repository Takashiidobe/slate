// INTERP-ONLY
// INTERP-ARGS: --flavor=msvc -target x86_64-pc-windows-msvc
#include <setjmp.h>

static jmp_buf env;
static int order;
static void jump_through_finally(void) {
  __try {
    longjmp(env, 4);
  } __finally {
    order = order * 10 + 2 + _abnormal_termination();
  }
}

int finally_runs_during_longjmp(void) {
  int r;
  order = 1;
  r = setjmp(env);
  if (r == 0)
    jump_through_finally();
  return order * 10 + r;
}
int except_does_not_catch_longjmp(void) {
  int r = setjmp(env);
  if (r == 0) {
    __try {
      longjmp(env, 5);
    } __except (1) {
      return 1;
    }
  }
  return r;
}

// CHECK: @jump_through_finally: ub invalid-jump in longjmp<void> at line 9
// CHECK-NEXT: @finally_runs_during_longjmp: return i32 134
// CHECK-NEXT: @except_does_not_catch_longjmp: return i32 5
