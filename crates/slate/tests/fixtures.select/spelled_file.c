#include "units/spelled_file.h"

const char *main_name(void) {
    return __FILE__;
}

const char *base_name(void) {
    return __BASE_FILE__;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}exit: 0
// CHECK-NEXT: file lib.rs
// CHECK-NEXT: #![allow(non_camel_case_types, non_snake_case, non_upper_case_globals, rustdoc::all)]
// CHECK-EMPTY:
// CHECK-NEXT: #[path = "spelled_file.rs"]
// CHECK-NEXT: mod __slate_unit_spelled_file;
// CHECK-NEXT: file spelled_file.rs
// CHECK-EMPTY:
// CHECK-NEXT: fn header_name() -> *const i8 {
// CHECK-NEXT:     c"./units/spelled_file.h".as_ptr()
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: extern "C-unwind" fn beside_name() -> *const i8 {
// CHECK-NEXT:     header_name()
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: extern "C-unwind" fn main_name() -> *const i8 {
// CHECK-NEXT:     c"spelled_file.c".as_ptr()
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: extern "C-unwind" fn base_name() -> *const i8 {
// CHECK-NEXT:     c"spelled_file.c".as_ptr()
// CHECK-NEXT: }
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
