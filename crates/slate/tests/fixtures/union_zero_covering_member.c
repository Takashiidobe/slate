#include <stdio.h>
#include <string.h>
union link { struct fd *next; void (*destroy)(void *); };
struct fd { short n; unsigned flags; const char *name; union link u; };
union spaced { struct { int a; char b; } m; char spacer[16]; };
union small { char c; struct { char a; int b; } s; };
static struct fd defs[2] = {{1, 2, "a", {0}}, {3, 4, "b"}};
static union spaced mutexes[2] = {{{1, 2}}, {{3}}};
int main(void) {
  struct fd x;
  union small y;
  union spaced z;
  memset(&x, 0, sizeof x);
  memset(&y, 0, sizeof y);
  memset(&z, 0, sizeof z);
  x.n = 5; y.c = 1; z.m.a = 7;
  printf("%d %d %d %d %d %d\n", defs[0].n + defs[1].n, mutexes[1].m.a, x.n, y.c, z.m.a, z.spacer[5]);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: union link {
// CHECK-NEXT:     next: *mut fd,
// CHECK-NEXT:     destroy: Option<unsafe extern "C-unwind" fn(*mut ())>,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl link {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         next: core::ptr::null_mut(),
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct fd {
// CHECK-NEXT:     n: i16,
// CHECK-NEXT:     flags: u32,
// CHECK-NEXT:     name: *const i8,
// CHECK-NEXT:     u: link,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl fd {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         n: 0i16,
// CHECK-NEXT:         flags: 0u32,
// CHECK-NEXT:         name: core::ptr::null(),
// CHECK-NEXT:         u: link::ZERO,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: union spaced {
// CHECK-NEXT:     m: __SlateRecord_union_zero_covering_member_c_5,
// CHECK-NEXT:     spacer: [i8; 16],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl spaced {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         spacer: [0i8; 16],
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_union_zero_covering_member_c_5 {
// CHECK-NEXT:     a: i32,
// CHECK-NEXT:     b: i8,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: union small {
// CHECK-NEXT:     c: i8,
// CHECK-NEXT:     s: __SlateRecord_union_zero_covering_member_c_6,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_union_zero_covering_member_c_6 {
// CHECK-NEXT:     a: i8,
// CHECK-NEXT:     b: i32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlign16<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: static mut defs: __SlateAlign16<[fd; 2]> = __SlateAlign16(
// CHECK-NEXT:     [
// CHECK-NEXT:         fd {
// CHECK-NEXT:             n: 1i16,
// CHECK-NEXT:             flags: 2u32,
// CHECK-NEXT:             name: c"a".as_ptr(),
// CHECK-NEXT:             u: link {
// CHECK-NEXT:                 next: core::ptr::null_mut::<fd>(),
// CHECK-NEXT:             },
// CHECK-NEXT:         },
// CHECK-NEXT:         fd {
// CHECK-NEXT:             n: 3i16,
// CHECK-NEXT:             flags: 4u32,
// CHECK-NEXT:             name: c"b".as_ptr(),
// CHECK-NEXT:             ..fd::ZERO
// CHECK-NEXT:         },
// CHECK-NEXT:     ],
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: static mut mutexes: __SlateAlign16<[spaced; 2]> = __SlateAlign16(
// CHECK-NEXT:     [
// CHECK-NEXT:         {
// CHECK-NEXT:             let mut [[T_0:__t[0-9]+]]: spaced = unsafe { core::mem::zeroed() };
// CHECK-NEXT:             [[T_0]].m = {
// CHECK-NEXT:                 let mut [[T_1:__t[0-9]+]]: __SlateRecord_union_zero_covering_member_c_5 = unsafe {
// CHECK-NEXT:                     core::mem::zeroed()
// CHECK-NEXT:                 };
// CHECK-NEXT:                 [[T_1]].a = 1i32;
// CHECK-NEXT:                 [[T_1]].b = 2i8;
// CHECK-NEXT:                 [[T_1]]
// CHECK-NEXT:             };
// CHECK-NEXT:             [[T_0]]
// CHECK-NEXT:         },
// CHECK-NEXT:         {
// CHECK-NEXT:             let mut [[T_2:__t[0-9]+]]: spaced = unsafe { core::mem::zeroed() };
// CHECK-NEXT:             [[T_2]].m = {
// CHECK-NEXT:                 let mut [[T_3:__t[0-9]+]]: __SlateRecord_union_zero_covering_member_c_5 = unsafe {
// CHECK-NEXT:                     core::mem::zeroed()
// CHECK-NEXT:                 };
// CHECK-NEXT:                 [[T_3]].a = 3i32;
// CHECK-NEXT:                 [[T_3]]
// CHECK-NEXT:             };
// CHECK-NEXT:             [[T_2]]
// CHECK-NEXT:         },
// CHECK-NEXT:     ],
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut y: small = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut x: fd = fd::ZERO;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_bytes(
// CHECK-NEXT:             core::ptr::addr_of_mut!(y) as *mut u8,
// CHECK-NEXT:             0u8,
// CHECK-NEXT:             (core::mem::size_of::<small>() as u64) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut z: spaced = spaced::ZERO;
// CHECK-NEXT:     x.n = 5;
// CHECK-NEXT:     y.c = 1;
// CHECK-NEXT:     z.m.a = 7;
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {} {} {} {} {}",
// CHECK-NEXT:         unsafe { (defs.0[0].n as i32) + (defs.0[1].n as i32) },
// CHECK-NEXT:         unsafe { mutexes.0[1].m.a },
// CHECK-NEXT:         x.n as i32,
// CHECK-NEXT:         unsafe { y.c as i32 },
// CHECK-NEXT:         unsafe { z.m.a },
// CHECK-NEXT:         unsafe { z.spacer[5] as i32 }
// CHECK-NEXT:     );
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
