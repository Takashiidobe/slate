#include <stdio.h>

// @check-fn-begin
int main(void) {
  fputs("bye\n", stderr);
  return 0;
}
// @check-fn-end

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK-LABEL: {{^}}fn __slate_main() -> i32 {
// CHECK-NEXT:     eprintln!("bye");
// CHECK-NEXT:     0
// CHECK: {{^}}}
// SLATE-FILECHECK-END
