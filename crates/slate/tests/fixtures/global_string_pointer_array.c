#include <stdio.h>

static char *names[] = {"alpha", "beta"};

// @check-fn-begin
int main(void) {
  printf("%s %s\n", names[0], names[1]);
}
// @check-fn-end

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK-LABEL: {{^}}fn __slate_main() -> i32 {
// CHECK-NEXT:     slate_support::c_println!(
// CHECK-NEXT:         "{} {}",
// CHECK-NEXT:         unsafe { slate_support::c_text(names.0[0]) },
// CHECK-NEXT:         unsafe { slate_support::c_text(names.0[1]) }
// CHECK-NEXT:     );
// CHECK-NEXT:     0
// CHECK: {{^}}}
// SLATE-FILECHECK-END
