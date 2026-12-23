// REFINE-ARGS: -target x86_64-unknown-linux-gnu
void exit(int);
void abort(void);
volatile int v;

int same_status(void) { exit(3); }
int other_status(void) { exit(3); }
int abort_is_not_exit(void) { abort(); }
int return_is_not_exit(void) { exit(0); }
int drops_volatile_write(void) { v = 1; exit(3); }

// CHECK: @same_status: refines (1 inputs)
// CHECK-NEXT: @other_status: violation at (): source exit 3, target exit 4
// CHECK-NEXT: @abort_is_not_exit: violation at (): source abort, target exit 1
// CHECK-NEXT: @return_is_not_exit: violation at (): source exit 0, target return i32 0
// CHECK-NEXT: @drops_volatile_write: violation at (): observable trace mismatch at event 0: {{.*}}
