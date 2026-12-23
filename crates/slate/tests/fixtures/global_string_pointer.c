#include <stdio.h>

char *bom_original = "Hi";

// @check-fn-begin
int main(void) {
  printf("%c %s\n", *bom_original, bom_original);
  return 0;
}
// @check-fn-end

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK-LABEL: {{^}}fn __slate_main() -> i32 {
// CHECK-NEXT:     slate_support::c_println!(
// CHECK-NEXT:         "{} {}",
// CHECK-NEXT:         slate_support::c_byte(unsafe { *bom_original as u8 }),
// CHECK-NEXT:         unsafe { slate_support::c_text(bom_original) }
// CHECK-NEXT:     );
// CHECK-NEXT:     0
// CHECK: {{^}}}
// SLATE-FILECHECK-END
