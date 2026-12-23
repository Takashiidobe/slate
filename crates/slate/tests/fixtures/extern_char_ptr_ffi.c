#include <stdio.h>
#include <string.h>

// @check-fn-begin
int main(void) {
  const char *msg = "hello";
  size_t      n   = strlen(msg);
  puts(msg);
  printf("%zu\n", n);
  return 0;
}
// @check-fn-end

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK-LABEL: {{^}}fn __slate_main() -> i32 {
// CHECK-NEXT:     let msg: &str = "hello";
// CHECK-NEXT:     let n: u64 = msg.len() as u64;
// CHECK-NEXT:     println!("{}", msg);
// CHECK-NEXT:     println!("{}", n);
// CHECK-NEXT:     0
// CHECK: {{^}}}
// SLATE-FILECHECK-END
