#include <stdio.h>

// @check-fn-begin
int main(void) {
  printf("%5s|%-5s|%.1s|%6.1s\n", "hi", "hi", "hi", "hi");
  return 0;
}
// @check-fn-end

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK-LABEL: {{^}}fn __slate_main() -> i32 {
// CHECK-NEXT:     println!("{:>5}|{:<5}|h|{:>6}", "hi", "hi", "h");
// CHECK-NEXT:     0
// CHECK: {{^}}}
// SLATE-FILECHECK-END
