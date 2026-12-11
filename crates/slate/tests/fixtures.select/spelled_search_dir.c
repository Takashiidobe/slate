#include <spelled_search_dir.h>

const char *angled_name(void) {
    return header_name();
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}exit: 0
// CHECK-NEXT: file lib.rs
// CHECK-NEXT: #![allow(non_camel_case_types, non_snake_case, non_upper_case_globals, rustdoc::all)]
// CHECK-EMPTY:
// CHECK-NEXT: #[path = "spelled_search_dir.rs"]
// CHECK-NEXT: mod __slate_unit_spelled_search_dir;
// CHECK-NEXT: file spelled_search_dir.rs
// CHECK-EMPTY:
// CHECK-NEXT: fn header_name() -> *const i8 {
// CHECK-NEXT:     c"./units/spelled_search_dir.h".as_ptr()
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: extern "C-unwind" fn angled_name() -> *const i8 {
// CHECK-NEXT:     header_name()
// CHECK-NEXT: }
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
