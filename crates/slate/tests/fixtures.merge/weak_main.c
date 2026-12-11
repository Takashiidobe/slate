// merge-sources: units/weak_main_helper.c
// merge-second-target: linux-i686 i686-unknown-linux-gnu clang
#include <stdio.h>

int helper(void);

int main(void) {
    printf("strong main %d\n", helper());
    return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}target linux-i686: 2 compiles
// CHECK-NEXT:   units/weak_main_helper.c: [] 1 compiled
// CHECK-NEXT:   weak_main.c: [] 1 compiled
// CHECK-NEXT: target linux-x86_64: 2 compiles
// CHECK-NEXT:   units/weak_main_helper.c: [] 1 compiled
// CHECK-NEXT:   weak_main.c: [] 1 compiled
// CHECK-NEXT: total: 4 compiles across 2 targets
// CHECK-NEXT: unit weak_main_helper: 2 items, 0 gated, 0 duplicated functions
// CHECK-NEXT: unit weak_main: 4 items, 0 gated, 0 duplicated functions
// CHECK-NEXT: macros: 0 function-like, 0 lifted at least once (expansions counted per distinct compile)
// CHECK-NEXT: projection: 6 checked, 0 not translatable, 0 mismatches
// CHECK-NEXT: signatures: 2 shared symbols, 0 mismatches
// CHECK-NEXT: exit: 0
// CHECK-NEXT: file main.rs
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[path = "weak_main_helper.rs"]
// CHECK-NEXT: mod __slate_unit_weak_main_helper;
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: unsafe extern "C-unwind" fn main(
// CHECK-NEXT:     argc: i32,
// CHECK-NEXT:     argv: *mut *mut core::ffi::c_char,
// CHECK-NEXT:     envp: *mut *mut core::ffi::c_char,
// CHECK-NEXT: ) -> i32 {
// CHECK-NEXT:     unsafe { __slate_main() }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: //! merge-sources: units/weak_main_helper.c
// CHECK-NEXT: //!
// CHECK-NEXT: //! merge-second-target: linux-i686 i686-unknown-linux-gnu clang
// CHECK-NEXT: #[cfg(not(all(any(target_arch = "x86", target_arch = "x86_64"), target_os = "linux", target_env = "gnu")))]
// CHECK-NEXT: compile_error!("this crate was not translated for this target");
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     println!("strong main {}", unsafe { helper() });
// CHECK-NEXT:     0
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "C" {
// CHECK-NEXT:     fn helper() -> i32;
// CHECK-NEXT: }
// CHECK-NEXT: file weak_main_helper.rs
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: extern "C-unwind" fn helper() -> i32 {
// CHECK-NEXT:     7
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "C" {
// CHECK-NEXT:     #[link_name = "main"]
// CHECK-NEXT:     fn main() -> i32;
// CHECK-NEXT: }
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
