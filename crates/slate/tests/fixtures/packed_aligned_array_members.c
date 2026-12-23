#include <stdio.h>
#include <string.h>
struct sub { char c; int q[2]; };
typedef struct __attribute__((packed, aligned(16))) { char pad; int a[4]; struct sub s[2]; float _Complex z[2]; int m[2][3]; long long b; } T;
static T shared;
static const T fixed = { 1, {2, 3, 4, 5}, {{6, {7, 8}}, {9, {10, 11}}}, {0}, {{1, 2, 3}, {4, 5, 6}}, 12 };
void through(T *x, int i) {
  x->a[i] = 7; x->a[i] += 2; x->a[i]++; x->s[1].q[i & 1] = i; x->m[1][i] = 5; x->z[1] = 3; x->b -= 4;
}
int local(int i) {
  T y; memset(&y, 0, sizeof y);
  y.a[i] = -1; y.a[1] = i; y.a[i] += 3; y.a[2]++; --y.a[3];
  y.s[1].q[i] = 4; y.s[i].c = 2; y.s[i].q[1] *= 5; y.m[1][i] = 6; y.m[i][2] |= 8; y.z[i] = 9; __real__ y.z[0] = 2;
  struct sub copy = y.s[1]; y.s[0] = copy;
  int total = 0;
  for (int k = 0; k < 4; k++) total += y.a[k] * (k + 1);
  memcpy(y.a, y.m[1], 8);
  return total + y.a[1] + y.s[0].q[1] + y.s[1].q[1] * 3 + y.m[1][2] + (int)__real__ y.z[i] + copy.c;
}
int stat(int i) { shared.a[i] = 5; shared.a[i] <<= 1; shared.m[i][i] = fixed.m[i][2]; return shared.a[i] + shared.m[i][i] + fixed.a[i] + fixed.s[i].q[0]; }
int main(void) {
  T x; memset(&x, 0, sizeof x); x.b = 9;
  through(&x, 1);
  printf("%d %d %d %d %lld\n", x.a[1], x.s[1].q[1], x.m[1][1], (int)__real__ x.z[1], x.b);
  printf("%d %d %d\n", local(1), local(0), stat(1));
  for (unsigned i = 0; i < sizeof x; i++) printf("%d ", ((unsigned char *)&x)[i]);
  printf("\n");
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct sub {
// CHECK-NEXT:     c: i8,
// CHECK-NEXT:     q: [i32; 2],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_packed_aligned_array_members_c_4 {
// CHECK-NEXT:     pad: core::mem::MaybeUninit<[u8; 1]>,
// CHECK-NEXT:     a: core::mem::MaybeUninit<[u8; 16]>,
// CHECK-NEXT:     s: core::mem::MaybeUninit<[u8; 24]>,
// CHECK-NEXT:     z: core::mem::MaybeUninit<[u8; 16]>,
// CHECK-NEXT:     m: core::mem::MaybeUninit<[u8; 24]>,
// CHECK-NEXT:     b: core::mem::MaybeUninit<[u8; 8]>,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static mut shared: __SlateRecord_packed_aligned_array_members_c_4 = unsafe {
// CHECK-NEXT:     core::mem::zeroed()
// CHECK-NEXT: };
// CHECK-EMPTY:
// CHECK-NEXT: static fixed: __SlateRecord_packed_aligned_array_members_c_4 = {
// CHECK-NEXT:     let mut [[T_0:__t[0-9]+]]: __SlateRecord_packed_aligned_array_members_c_4 = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe { (core::ptr::addr_of_mut!([[T_0]].pad) as *mut i8).write_unaligned(1i8) };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (core::ptr::addr_of_mut!([[T_0]].a) as *mut [i32; 4])
// CHECK-NEXT:             .write_unaligned([2i32, 3i32, 4i32, 5i32])
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (core::ptr::addr_of_mut!([[T_0]].s) as *mut [sub; 2])
// CHECK-NEXT:             .write_unaligned(
// CHECK-NEXT:                 [
// CHECK-NEXT:                     {
// CHECK-NEXT:                         let mut [[T_1:__t[0-9]+]]: sub = core::mem::zeroed();
// CHECK-NEXT:                         [[T_1]].c = 6i8;
// CHECK-NEXT:                         [[T_1]].q = [7i32, 8i32];
// CHECK-NEXT:                         [[T_1]]
// CHECK-NEXT:                     },
// CHECK-NEXT:                     {
// CHECK-NEXT:                         let mut [[T_2:__t[0-9]+]]: sub = core::mem::zeroed();
// CHECK-NEXT:                         [[T_2]].c = 9i8;
// CHECK-NEXT:                         [[T_2]].q = [10i32, 11i32];
// CHECK-NEXT:                         [[T_2]]
// CHECK-NEXT:                     },
// CHECK-NEXT:                 ],
// CHECK-NEXT:             )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (core::ptr::addr_of_mut!([[T_0]].z) as *mut [num_complex::Complex<f32>; 2])
// CHECK-NEXT:             .write_unaligned(
// CHECK-NEXT:                 {
// CHECK-NEXT:                     let mut [[T_3:__t[0-9]+]]: [num_complex::Complex<f32>; 2] = core::mem::zeroed();
// CHECK-NEXT:                     [[T_3]][0] = num_complex::Complex {
// CHECK-NEXT:                         re: 0i32 as f32,
// CHECK-NEXT:                         im: 0.0,
// CHECK-NEXT:                     };
// CHECK-NEXT:                     [[T_3]]
// CHECK-NEXT:                 },
// CHECK-NEXT:             )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (core::ptr::addr_of_mut!([[T_0]].m) as *mut {{\[\[}}i32; 3]; 2])
// CHECK-NEXT:             .write_unaligned({{\[\[}}1i32, 2i32, 3i32], [4i32, 5i32, 6i32]])
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe { (core::ptr::addr_of_mut!([[T_0]].b) as *mut i64).write_unaligned(12i64) };
// CHECK-NEXT:     [[T_0]]
// CHECK-NEXT: };
// CHECK-EMPTY:
// CHECK-NEXT: fn through(x: &mut __SlateRecord_packed_aligned_array_members_c_4, i: i32) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         ((core::ptr::addr_of_mut!((*x).a) as *mut [i32; 4]) as *mut i32)
// CHECK-NEXT:             .offset(i as isize)
// CHECK-NEXT:             .write_unaligned(7i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         ((core::ptr::addr_of_mut!((*x).a) as *mut [i32; 4]) as *mut i32)
// CHECK-NEXT:             .offset(i as isize)
// CHECK-NEXT:             .write_unaligned(
// CHECK-NEXT:                 ((core::ptr::addr_of_mut!((*x).a) as *mut [i32; 4]) as *mut i32)
// CHECK-NEXT:                     .offset(i as isize)
// CHECK-NEXT:                     .read_unaligned() + 2,
// CHECK-NEXT:             )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         ((core::ptr::addr_of_mut!((*x).a) as *mut [i32; 4]) as *mut i32)
// CHECK-NEXT:             .offset(i as isize)
// CHECK-NEXT:             .write_unaligned(
// CHECK-NEXT:                 ((core::ptr::addr_of_mut!((*x).a) as *mut [i32; 4]) as *mut i32)
// CHECK-NEXT:                     .offset(i as isize)
// CHECK-NEXT:                     .read_unaligned() + 1,
// CHECK-NEXT:             )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (core::ptr::addr_of_mut!((*((core::ptr::addr_of_mut!((*x).s) as *mut [sub; 2])
// CHECK-NEXT:                     as *mut sub)
// CHECK-NEXT:                 .add(1)).q) as *mut i32)
// CHECK-NEXT:             .offset((i & 1) as isize)
// CHECK-NEXT:             .write_unaligned(i)
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (core::ptr::addr_of_mut!(*((core::ptr::addr_of_mut!((*x).m)
// CHECK-NEXT:                     as *mut {{\[\[}}i32; 3]; 2]) as *mut [i32; 3])
// CHECK-NEXT:                 .add(1)) as *mut i32)
// CHECK-NEXT:             .offset(i as isize)
// CHECK-NEXT:             .write_unaligned(5i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         ((core::ptr::addr_of_mut!((*x).z) as *mut [num_complex::Complex<f32>; 2])
// CHECK-NEXT:                 as *mut num_complex::Complex<f32>)
// CHECK-NEXT:             .add(1)
// CHECK-NEXT:             .write_unaligned(
// CHECK-NEXT:                 num_complex::Complex {
// CHECK-NEXT:                     re: 3i32 as f32,
// CHECK-NEXT:                     im: 0.0,
// CHECK-NEXT:                 },
// CHECK-NEXT:             )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (core::ptr::addr_of_mut!((*x).b) as *mut i64)
// CHECK-NEXT:             .write_unaligned(
// CHECK-NEXT:                 (core::ptr::addr_of!((*x).b) as *const i64).read_unaligned() - 4,
// CHECK-NEXT:             )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn local(i: i32) -> i32 {
// CHECK-NEXT:     let mut y: __SlateRecord_packed_aligned_array_members_c_4 = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_bytes(core::ptr::addr_of_mut!(y) as *mut u8, 0u8, 96 as usize)
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         ((core::ptr::addr_of_mut!(y.a) as *mut [i32; 4]) as *mut i32)
// CHECK-NEXT:             .offset(i as isize)
// CHECK-NEXT:             .write_unaligned(-1i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         ((core::ptr::addr_of_mut!(y.a) as *mut [i32; 4]) as *mut i32)
// CHECK-NEXT:             .add(1)
// CHECK-NEXT:             .write_unaligned(i)
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         ((core::ptr::addr_of_mut!(y.a) as *mut [i32; 4]) as *mut i32)
// CHECK-NEXT:             .offset(i as isize)
// CHECK-NEXT:             .write_unaligned(
// CHECK-NEXT:                 ((core::ptr::addr_of_mut!(y.a) as *mut [i32; 4]) as *mut i32)
// CHECK-NEXT:                     .offset(i as isize)
// CHECK-NEXT:                     .read_unaligned() + 3,
// CHECK-NEXT:             )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         ((core::ptr::addr_of_mut!(y.a) as *mut [i32; 4]) as *mut i32)
// CHECK-NEXT:             .add(2)
// CHECK-NEXT:             .write_unaligned(
// CHECK-NEXT:                 ((core::ptr::addr_of_mut!(y.a) as *mut [i32; 4]) as *mut i32)
// CHECK-NEXT:                     .add(2)
// CHECK-NEXT:                     .read_unaligned() + 1,
// CHECK-NEXT:             )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         ((core::ptr::addr_of_mut!(y.a) as *mut [i32; 4]) as *mut i32)
// CHECK-NEXT:             .add(3)
// CHECK-NEXT:             .write_unaligned(
// CHECK-NEXT:                 ((core::ptr::addr_of_mut!(y.a) as *mut [i32; 4]) as *mut i32)
// CHECK-NEXT:                     .add(3)
// CHECK-NEXT:                     .read_unaligned() - 1,
// CHECK-NEXT:             )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (core::ptr::addr_of_mut!((*((core::ptr::addr_of_mut!(y.s) as *mut [sub; 2])
// CHECK-NEXT:                     as *mut sub)
// CHECK-NEXT:                 .add(1)).q) as *mut i32)
// CHECK-NEXT:             .offset(i as isize)
// CHECK-NEXT:             .write_unaligned(4i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::addr_of_mut!((*((core::ptr::addr_of_mut!(y.s) as *mut [sub; 2])
// CHECK-NEXT:                     as *mut sub)
// CHECK-NEXT:                 .offset(i as isize)).c)
// CHECK-NEXT:             .write_unaligned(2i8)
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (core::ptr::addr_of_mut!((*((core::ptr::addr_of_mut!(y.s) as *mut [sub; 2])
// CHECK-NEXT:                     as *mut sub)
// CHECK-NEXT:                 .offset(i as isize)).q) as *mut i32)
// CHECK-NEXT:             .add(1)
// CHECK-NEXT:             .write_unaligned(
// CHECK-NEXT:                 (core::ptr::addr_of_mut!((*((core::ptr::addr_of_mut!(y.s)
// CHECK-NEXT:                             as *mut [sub; 2]) as *mut sub)
// CHECK-NEXT:                         .offset(i as isize)).q) as *mut i32)
// CHECK-NEXT:                     .add(1)
// CHECK-NEXT:                     .read_unaligned() * 5,
// CHECK-NEXT:             )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (core::ptr::addr_of_mut!(*((core::ptr::addr_of_mut!(y.m) as *mut {{\[\[}}i32; 3]; 2])
// CHECK-NEXT:                     as *mut [i32; 3])
// CHECK-NEXT:                 .add(1)) as *mut i32)
// CHECK-NEXT:             .offset(i as isize)
// CHECK-NEXT:             .write_unaligned(6i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (core::ptr::addr_of_mut!(*((core::ptr::addr_of_mut!(y.m) as *mut {{\[\[}}i32; 3]; 2])
// CHECK-NEXT:                     as *mut [i32; 3])
// CHECK-NEXT:                 .offset(i as isize)) as *mut i32)
// CHECK-NEXT:             .add(2)
// CHECK-NEXT:             .write_unaligned(
// CHECK-NEXT:                 (core::ptr::addr_of_mut!(*((core::ptr::addr_of_mut!(y.m)
// CHECK-NEXT:                             as *mut {{\[\[}}i32; 3]; 2]) as *mut [i32; 3])
// CHECK-NEXT:                         .offset(i as isize)) as *mut i32)
// CHECK-NEXT:                     .add(2)
// CHECK-NEXT:                     .read_unaligned() | 8,
// CHECK-NEXT:             )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         ((core::ptr::addr_of_mut!(y.z) as *mut [num_complex::Complex<f32>; 2])
// CHECK-NEXT:                 as *mut num_complex::Complex<f32>)
// CHECK-NEXT:             .offset(i as isize)
// CHECK-NEXT:             .write_unaligned(
// CHECK-NEXT:                 num_complex::Complex {
// CHECK-NEXT:                     re: 9i32 as f32,
// CHECK-NEXT:                     im: 0.0,
// CHECK-NEXT:                 },
// CHECK-NEXT:             )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::addr_of_mut!((*((core::ptr::addr_of_mut!(y.z)
// CHECK-NEXT:                     as *mut [num_complex::Complex<f32>; 2])
// CHECK-NEXT:                     as *mut num_complex::Complex<f32>)
// CHECK-NEXT:                 .add(0)).re)
// CHECK-NEXT:             .write_unaligned(2i32 as f32)
// CHECK-NEXT:     };
// CHECK-NEXT:     let copy: sub = unsafe {
// CHECK-NEXT:         ((core::ptr::addr_of_mut!(y.s) as *mut [sub; 2]) as *mut sub)
// CHECK-NEXT:             .add(1)
// CHECK-NEXT:             .read_unaligned()
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         ((core::ptr::addr_of_mut!(y.s) as *mut [sub; 2]) as *mut sub)
// CHECK-NEXT:             .add(0)
// CHECK-NEXT:             .write_unaligned(copy)
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut total: i32 = 0;
// CHECK-NEXT:     for k in 0i32..4i32 {
// CHECK-NEXT:         total += (unsafe {
// CHECK-NEXT:             ((core::ptr::addr_of_mut!(y.a) as *mut [i32; 4]) as *mut i32)
// CHECK-NEXT:                 .offset(k as isize)
// CHECK-NEXT:                 .read_unaligned()
// CHECK-NEXT:         }) * (k + 1);
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             (core::ptr::addr_of_mut!(*((core::ptr::addr_of_mut!(y.m)
// CHECK-NEXT:                     as *mut {{\[\[}}i32; 3]; 2]) as *mut [i32; 3])
// CHECK-NEXT:                 .add(1)) as *const ()) as *const u8,
// CHECK-NEXT:             ((core::ptr::addr_of_mut!(y.a) as *mut [i32; 4]) as *mut ()) as *mut u8,
// CHECK-NEXT:             8 as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     total
// CHECK-NEXT:         + unsafe {
// CHECK-NEXT:             ((core::ptr::addr_of_mut!(y.a) as *mut [i32; 4]) as *mut i32)
// CHECK-NEXT:                 .add(1)
// CHECK-NEXT:                 .read_unaligned()
// CHECK-NEXT:         }
// CHECK-NEXT:         + unsafe {
// CHECK-NEXT:             (core::ptr::addr_of_mut!((*((core::ptr::addr_of_mut!(y.s) as *mut [sub; 2])
// CHECK-NEXT:                         as *mut sub)
// CHECK-NEXT:                     .add(0)).q) as *mut i32)
// CHECK-NEXT:                 .add(1)
// CHECK-NEXT:                 .read_unaligned()
// CHECK-NEXT:         }
// CHECK-NEXT:         + (unsafe {
// CHECK-NEXT:             (core::ptr::addr_of_mut!((*((core::ptr::addr_of_mut!(y.s) as *mut [sub; 2])
// CHECK-NEXT:                         as *mut sub)
// CHECK-NEXT:                     .add(1)).q) as *mut i32)
// CHECK-NEXT:                 .add(1)
// CHECK-NEXT:                 .read_unaligned()
// CHECK-NEXT:         }) * 3
// CHECK-NEXT:         + unsafe {
// CHECK-NEXT:             (core::ptr::addr_of_mut!(*((core::ptr::addr_of_mut!(y.m)
// CHECK-NEXT:                         as *mut {{\[\[}}i32; 3]; 2]) as *mut [i32; 3])
// CHECK-NEXT:                     .add(1)) as *mut i32)
// CHECK-NEXT:                 .add(2)
// CHECK-NEXT:                 .read_unaligned()
// CHECK-NEXT:         }
// CHECK-NEXT:         + unsafe {
// CHECK-NEXT:             core::ptr::addr_of!((*((core::ptr::addr_of_mut!(y.z)
// CHECK-NEXT:                         as *mut [num_complex::Complex<f32>; 2])
// CHECK-NEXT:                         as *mut num_complex::Complex<f32>)
// CHECK-NEXT:                     .offset(i as isize)).re)
// CHECK-NEXT:                 .read_unaligned() as i32
// CHECK-NEXT:         } + (copy.c as i32)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn stat(i: i32) -> i32 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         ((core::ptr::addr_of_mut!(shared.a) as *mut [i32; 4]) as *mut i32)
// CHECK-NEXT:             .offset(i as isize)
// CHECK-NEXT:             .write_unaligned(5i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         ((core::ptr::addr_of_mut!(shared.a) as *mut [i32; 4]) as *mut i32)
// CHECK-NEXT:             .offset(i as isize)
// CHECK-NEXT:             .write_unaligned(
// CHECK-NEXT:                 ((core::ptr::addr_of_mut!(shared.a) as *mut [i32; 4]) as *mut i32)
// CHECK-NEXT:                     .offset(i as isize)
// CHECK-NEXT:                     .read_unaligned() << 1i32,
// CHECK-NEXT:             )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (core::ptr::addr_of_mut!(*((core::ptr::addr_of_mut!(shared.m)
// CHECK-NEXT:                     as *mut {{\[\[}}i32; 3]; 2]) as *mut [i32; 3])
// CHECK-NEXT:                 .offset(i as isize)) as *mut i32)
// CHECK-NEXT:             .offset(i as isize)
// CHECK-NEXT:             .write_unaligned(
// CHECK-NEXT:                 (core::ptr::addr_of!(*((core::ptr::addr_of!(fixed.m)
// CHECK-NEXT:                             as *mut {{\[\[}}i32; 3]; 2]) as *const [i32; 3])
// CHECK-NEXT:                         .offset(i as isize)) as *const i32)
// CHECK-NEXT:                     .add(2)
// CHECK-NEXT:                     .read_unaligned(),
// CHECK-NEXT:             )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         ((core::ptr::addr_of_mut!(shared.a) as *mut [i32; 4]) as *mut i32)
// CHECK-NEXT:             .offset(i as isize)
// CHECK-NEXT:             .read_unaligned()
// CHECK-NEXT:             + (core::ptr::addr_of_mut!(*((core::ptr::addr_of_mut!(shared.m)
// CHECK-NEXT:                         as *mut {{\[\[}}i32; 3]; 2]) as *mut [i32; 3])
// CHECK-NEXT:                     .offset(i as isize)) as *mut i32)
// CHECK-NEXT:                 .offset(i as isize)
// CHECK-NEXT:                 .read_unaligned()
// CHECK-NEXT:             + ((core::ptr::addr_of!(fixed.a) as *mut [i32; 4]) as *const i32)
// CHECK-NEXT:                 .offset(i as isize)
// CHECK-NEXT:                 .read_unaligned()
// CHECK-NEXT:             + (core::ptr::addr_of!((*((core::ptr::addr_of!(fixed.s) as *mut [sub; 2])
// CHECK-NEXT:                         as *const sub)
// CHECK-NEXT:                     .offset(i as isize)).q) as *const i32)
// CHECK-NEXT:                 .add(0)
// CHECK-NEXT:                 .read_unaligned()
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut x: __SlateRecord_packed_aligned_array_members_c_4 = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_bytes(core::ptr::addr_of_mut!(x) as *mut u8, 0u8, 96 as usize)
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe { (core::ptr::addr_of_mut!(x.b) as *mut i64).write_unaligned(9i64) };
// CHECK-NEXT:     through(&mut x, 1);
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%d %d %d %d %lld\n".as_ptr(),
// CHECK-NEXT:             ((core::ptr::addr_of_mut!(x.a) as *mut [i32; 4]) as *mut i32)
// CHECK-NEXT:                 .add(1)
// CHECK-NEXT:                 .read_unaligned(),
// CHECK-NEXT:             (core::ptr::addr_of_mut!((*((core::ptr::addr_of_mut!(x.s) as *mut [sub; 2])
// CHECK-NEXT:                         as *mut sub)
// CHECK-NEXT:                     .add(1)).q) as *mut i32)
// CHECK-NEXT:                 .add(1)
// CHECK-NEXT:                 .read_unaligned(),
// CHECK-NEXT:             (core::ptr::addr_of_mut!(*((core::ptr::addr_of_mut!(x.m)
// CHECK-NEXT:                         as *mut {{\[\[}}i32; 3]; 2]) as *mut [i32; 3])
// CHECK-NEXT:                     .add(1)) as *mut i32)
// CHECK-NEXT:                 .add(1)
// CHECK-NEXT:                 .read_unaligned(),
// CHECK-NEXT:             core::ptr::addr_of!((*((core::ptr::addr_of_mut!(x.z)
// CHECK-NEXT:                         as *mut [num_complex::Complex<f32>; 2])
// CHECK-NEXT:                         as *mut num_complex::Complex<f32>)
// CHECK-NEXT:                     .add(1)).re)
// CHECK-NEXT:                 .read_unaligned() as i32,
// CHECK-NEXT:             (core::ptr::addr_of!(x.b) as *const i64).read_unaligned(),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     println!("{} {} {}", local(1), local(0), stat(1));
// CHECK-NEXT:     let mut i: u32 = 0;
// CHECK-NEXT:     while (i as u64) < 96 {
// CHECK-NEXT:         print!(
// CHECK-NEXT:             "{} ",
// CHECK-NEXT:             unsafe { *(core::ptr::addr_of_mut!(x) as *mut u8).add(i as usize) as i32 }
// CHECK-NEXT:         );
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         i = i.wrapping_add(1);
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("");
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
