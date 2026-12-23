#include <stdio.h>

// @check-fn-begin
int main(void) {
  char buf[4] = "hey";
  printf("%s\n", buf);
  return 0;
}
// @check-fn-end

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK-LABEL: {{^}}fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut buf: [i8; 4] = slate_support::__slate_chars(b"hey\0");
// CHECK-NEXT:     slate_support::c_println!("{}", unsafe { slate_support::c_text(buf.as_mut_ptr()) });
// CHECK-NEXT:     0
// CHECK: {{^}}}
// SLATE-FILECHECK-END
