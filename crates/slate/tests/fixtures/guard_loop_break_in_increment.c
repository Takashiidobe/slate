#include <stdio.h>
static int depth;
static void unlock(int **p) { if (*p) depth--; }
static int *lock(int *m) { depth++; return m; }
#define __scoped_guard(m, label) \
	for (int *scope __attribute__((cleanup(unlock))) = lock(m); scope; ({ goto label; })) \
		if (0) { label: break; } else
#define scoped_guard(m) __scoped_guard(m, __guard_label_##__LINE__)
static int tries;
static int pivot(void) { return ++tries > 2; }
int run(int custom)
{
	int m = 0;
	if (custom) {
again:
		printf("again %d depth %d\n", tries, depth);
	}
	scoped_guard(&m) {
		if (!pivot() && custom)
			goto again;
	}
	return depth;
}
int main(void)
{
	printf("%d\n", run(1));
	printf("%d\n", run(0));
	return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: static mut depth: i32 = unsafe { core::mem::zeroed() };
// CHECK-EMPTY:
// CHECK-NEXT: fn unlock(p: *mut *mut i32) {
// CHECK-NEXT:     if !unsafe { (*p).is_null() } {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             depth -= 1;
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn lock(m: *mut i32) -> *mut i32 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         depth += 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     m
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static mut tries: i32 = unsafe { core::mem::zeroed() };
// CHECK-EMPTY:
// CHECK-NEXT: fn pivot() -> i32 {
// CHECK-NEXT:     let [[V_0:__v[0-9]+]]: i32 = (unsafe { tries }) + 1;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         tries = [[V_0]];
// CHECK-NEXT:     }
// CHECK-NEXT:     ([[V_0]] > 2) as i32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn run(custom: i32) -> i32 {
// CHECK-NEXT:     let mut m: i32 = 0;
// CHECK-NEXT:     let mut scope: core::mem::MaybeUninit<*mut i32> = core::mem::MaybeUninit::uninit();
// CHECK-NEXT:     let [[SLATE_SLOT_0:__slate_slot_[0-9]+]]: *mut *mut i32 = core::ptr::addr_of_mut!(scope) as *mut *mut i32;
// CHECK-NEXT:     let __slate_cleanup_ptr_0 = [[SLATE_SLOT_0]];
// CHECK-NEXT:     let __slate_cleanup_armed_0 = core::cell::Cell::new(false);
// CHECK-NEXT:     let __slate_cleanup_0 = ::slate_support::Guard(
// CHECK-NEXT:         &mut || {
// CHECK-NEXT:             if __slate_cleanup_armed_0.get() {
// CHECK-NEXT:                 unsafe { unlock(__slate_cleanup_ptr_0 as *mut _) };
// CHECK-NEXT:             }
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut __slate_state: usize = 6usize;
// CHECK-NEXT:     if custom != 0 {
// CHECK-NEXT:         __slate_state = 5;
// CHECK-NEXT:     } else {
// CHECK-NEXT:         __slate_state = 4;
// CHECK-NEXT:     }
// CHECK-NEXT:     loop {
// CHECK-NEXT:         match __slate_state {
// CHECK-NEXT:             4 => {
// CHECK-NEXT:                 unsafe {
// CHECK-NEXT:                     core::ptr::write([[SLATE_SLOT_0]], lock(core::ptr::addr_of_mut!(m)))
// CHECK-NEXT:                 };
// CHECK-NEXT:                 __slate_cleanup_armed_0.set(true);
// CHECK-NEXT:                 if !unsafe { (*[[SLATE_SLOT_0]]).is_null() } {
// CHECK-NEXT:                     if false {
// CHECK-NEXT:                         break;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         if pivot() == 0 && custom != 0 {
// CHECK-NEXT:                             __slate_cleanup_armed_0.set(false);
// CHECK-NEXT:                             unlock([[SLATE_SLOT_0]] as *mut _);
// CHECK-NEXT:                             __slate_state = 5;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             break;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     break;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             _ => {
// CHECK-NEXT:                 println!("again {} depth {}", unsafe { tries }, unsafe { depth });
// CHECK-NEXT:                 __slate_state = 4;
// CHECK-NEXT:             }
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT:     __slate_cleanup_armed_0.set(false);
// CHECK-NEXT:     unlock([[SLATE_SLOT_0]] as *mut _);
// CHECK-NEXT:     unsafe { depth }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     println!("{}", run(1i32));
// CHECK-NEXT:     println!("{}", run(0i32));
// CHECK-NEXT:     0
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: unsafe extern "C-unwind" fn main(
// CHECK-NEXT:     argc: i32,
// CHECK-NEXT:     argv: *mut *mut core::ffi::c_char,
// CHECK-NEXT:     envp: *mut *mut core::ffi::c_char,
// CHECK-NEXT: ) -> i32 {
// CHECK-NEXT:     unsafe { __slate_main() }
// CHECK-NEXT: }
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
