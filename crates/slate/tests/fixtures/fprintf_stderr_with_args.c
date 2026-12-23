#include <stdio.h>

// @check-fn-begin
int main(void) {
  fprintf(stderr, "error: %d\n", 42);
  return 0;
}
// @check-fn-end

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK-LABEL: {{^}}fn __slate_main() -> i32 {
// CHECK-NEXT:     eprintln!("error: {}", 42i32);
// CHECK-NEXT:     0
// CHECK: {{^}}}
// SLATE-FILECHECK-END
