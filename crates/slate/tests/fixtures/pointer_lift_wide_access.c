#include <stdio.h>
#include <string.h>

struct W {
  long long a, b;
};

struct R {
  int n, m;
};

struct Four {
  int a, b, c, d;
};

static long long cast(const int *p) { return ((const struct W *)p)->b; }

static long long cast_local(const int *p) {
  const struct W *w = (const struct W *)p;
  return w->b;
}

static long long cast_void(const int *p) {
  const void *v = p;
  const struct W *w = v;
  return w->b;
}

static long long take(const struct W *w) { return w->b; }

static long long pass(const int *p) { return take((const struct W *)p); }

static long long take_void(const void *v) {
  return ((const struct W *)v)->b;
}

static long long pass_void(const int *p) { return take_void(p); }

static int project(const int *p) {
  const int *last = &((const struct Four *)p)->d;
  return *last;
}

static long long field(const struct R *p) { return *(const long long *)&p->m; }

static void write_wide(int *p) { ((struct W *)p)->b = 9; }

static int copy(const int *p) {
  int out[4];
  memcpy(out, p, 16);
  return out[3];
}

static int copy_count(const int *p, size_t bytes) {
  int out[4] = {0};
  memcpy(out, p, bytes);
  return out[3];
}

static void fill(int *p) { memset(p, 0, 16); }

static int compare(const int *p, const int *q) { return memcmp(p, q, 16); }

static int forward(const int *p) { return copy(p); }

static int narrow_copy(const struct R *p) {
  struct R out;
  memcpy(&out, p, sizeof out);
  return out.m;
}

static int same_size(const int *p) { return (int)*(const unsigned *)p; }

static int narrower(const int *p) { return *(const unsigned char *)p; }

static int round_trip(const struct R *p) {
  return ((const struct R *)(const void *)p)->m;
}

static int read_void(const void *v) { return ((const struct R *)v)->m; }

static int same_void(const struct R *p) { return read_void(p); }

static int first(const struct R *p) { return *(const int *)p; }

static int field_copy(const struct R *p) {
  int out;
  memcpy(&out, &p->m, sizeof out);
  return out;
}

#define INTS(name) _Alignas(16) int name[4] = {1, 2, 3, 4}

int main(void) {
  INTS(a);
  INTS(b);
  INTS(c);
  INTS(d);
  INTS(e);
  INTS(f);
  INTS(g);
  INTS(h);
  INTS(i);
  INTS(j);
  INTS(k);
  INTS(l);
  INTS(m);
  _Alignas(16) struct R pair[2] = {{1, 2}, {3, 4}};
  struct R r = {1, 2}, r2 = {3, 4}, r3 = {5, 6}, r4 = {7, 8}, r5 = {9, 10};
  int x = 5, y = 6;
  write_wide(f);
  fill(h);
  printf("%lld %lld %lld\n", cast(a), cast_local(b), cast_void(c));
  printf("%lld %lld %d\n", pass(d), pass_void(e), project(k));
  printf("%d %d %d %d\n", f[2], copy(g), h[3], compare(i, j));
  printf("%d %d %d\n", copy_count(l, sizeof l), forward(m),
         field(pair) != 0);
  printf("%d %d %d\n", narrow_copy(&r), same_size(&x), narrower(&y));
  printf("%d %d %d %d\n", round_trip(&r2), same_void(&r3), first(&r4),
         field_copy(&r5));
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct W {
// CHECK-NEXT:     a: i64,
// CHECK-NEXT:     b: i64,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct R {
// CHECK-NEXT:     n: i32,
// CHECK-NEXT:     m: i32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct Four {
// CHECK-NEXT:     a: i32,
// CHECK-NEXT:     b: i32,
// CHECK-NEXT:     c: i32,
// CHECK-NEXT:     d: i32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlign16<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "C" {
// CHECK-NEXT:     fn fflush(_0: *mut slate_support::FILE) -> i32;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: use slate_support::memcmp;
// CHECK-EMPTY:
// CHECK-NEXT: fn cast(p: &[i32]) -> i64 {
// CHECK-NEXT:     unsafe { (*(p.as_ptr() as *const W)).b }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn cast_local(p: &[i32]) -> i64 {
// CHECK-NEXT:     let w: *const W = p.as_ptr() as *const W;
// CHECK-NEXT:     unsafe { (*w).b }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn cast_void(p: &[i32]) -> i64 {
// CHECK-NEXT:     let v: *const () = p.as_ptr() as *const ();
// CHECK-NEXT:     let w: *const W = v as *const W;
// CHECK-NEXT:     unsafe { (*w).b }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn take(w: *const W) -> i64 {
// CHECK-NEXT:     unsafe { (*w).b }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn pass(p: &[i32]) -> i64 {
// CHECK-NEXT:     take(p.as_ptr() as *const W)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn take_void(v: *const ()) -> i64 {
// CHECK-NEXT:     unsafe { (*(v as *const W)).b }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn pass_void(p: &[i32]) -> i64 {
// CHECK-NEXT:     take_void(p.as_ptr() as *const ())
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn project(p: &[i32]) -> i32 {
// CHECK-NEXT:     let last: *const i32 = unsafe {
// CHECK-NEXT:         core::ptr::addr_of!((*(p.as_ptr() as *const Four)).d)
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe { *last }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn field(p: &[R]) -> i64 {
// CHECK-NEXT:     unsafe { *((core::ptr::addr_of!(p[0usize].m) as *const i32) as *const i64) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn write_wide(p: &mut [i32]) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (*(p.as_mut_ptr() as *mut W)).b = 9;
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn copy(p: &[i32]) -> i32 {
// CHECK-NEXT:     let mut out: __SlateAlign16<[i32; 4]> = __SlateAlign16([0i32; 4]);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             ((p.as_ptr() as *const ()) as *const core::ffi::c_void) as *const u8,
// CHECK-NEXT:             ((out.0.as_mut_ptr() as *mut ()) as *mut core::ffi::c_void) as *mut u8,
// CHECK-NEXT:             (16u64 as usize) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     out.0[3]
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn copy_count(p: &[i32], bytes: u64) -> i32 {
// CHECK-NEXT:     let mut out: __SlateAlign16<[i32; 4]> = __SlateAlign16(
// CHECK-NEXT:         {
// CHECK-NEXT:             let mut [[T_0:__t[0-9]+]]: [i32; 4] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:             [[T_0]][0] = 0i32;
// CHECK-NEXT:             [[T_0]]
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             ((p.as_ptr() as *const ()) as *const core::ffi::c_void) as *const u8,
// CHECK-NEXT:             ((out.0.as_mut_ptr() as *mut ()) as *mut core::ffi::c_void) as *mut u8,
// CHECK-NEXT:             (bytes as usize) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     out.0[3]
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn fill(p: &mut [i32]) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_bytes(
// CHECK-NEXT:             ((p.as_mut_ptr() as *mut ()) as *mut core::ffi::c_void) as *mut u8,
// CHECK-NEXT:             (0i32 as i32) as u8,
// CHECK-NEXT:             (16u64 as usize) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn compare(p: &[i32], q: &[i32]) -> i32 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         memcmp(
// CHECK-NEXT:             (p.as_ptr() as *const ()) as *const core::ffi::c_void,
// CHECK-NEXT:             (q.as_ptr() as *const ()) as *const core::ffi::c_void,
// CHECK-NEXT:             16u64 as usize,
// CHECK-NEXT:         ) as i32
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn forward(p: &[i32]) -> i32 {
// CHECK-NEXT:     copy(p)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn narrow_copy(p: &R) -> i32 {
// CHECK-NEXT:     let mut out: R = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             (((p as *const R) as *const ()) as *const core::ffi::c_void) as *const u8,
// CHECK-NEXT:             ((core::ptr::addr_of_mut!(out) as *mut ()) as *mut core::ffi::c_void)
// CHECK-NEXT:                 as *mut u8,
// CHECK-NEXT:             ((core::mem::size_of::<R>() as u64) as usize) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     out.m
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn same_size(p: &i32) -> i32 {
// CHECK-NEXT:     unsafe { *((p as *const i32) as *const u32) as i32 }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn narrower(p: &i32) -> i32 {
// CHECK-NEXT:     unsafe { *((p as *const i32) as *const u8) as i32 }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn round_trip(p: &R) -> i32 {
// CHECK-NEXT:     unsafe { (*(((p as *const R) as *const ()) as *const R)).m }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn read_void(v: *const ()) -> i32 {
// CHECK-NEXT:     unsafe { (*(v as *const R)).m }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn same_void(p: &R) -> i32 {
// CHECK-NEXT:     read_void((p as *const R) as *const ())
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn first(p: &R) -> i32 {
// CHECK-NEXT:     unsafe { *((p as *const R) as *const i32) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn field_copy(p: &R) -> i32 {
// CHECK-NEXT:     let mut out: i32 = 0;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             (((core::ptr::addr_of!((*p).m) as *const i32) as *const ())
// CHECK-NEXT:                 as *const core::ffi::c_void) as *const u8,
// CHECK-NEXT:             ((core::ptr::addr_of_mut!(out) as *mut ()) as *mut core::ffi::c_void)
// CHECK-NEXT:                 as *mut u8,
// CHECK-NEXT:             ((core::mem::size_of::<i32>() as u64) as usize) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     out
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let a: __SlateAlign16<[i32; 4]> = __SlateAlign16([1i32, 2i32, 3i32, 4i32]);
// CHECK-NEXT:     let b: __SlateAlign16<[i32; 4]> = __SlateAlign16([1i32, 2i32, 3i32, 4i32]);
// CHECK-NEXT:     let c: __SlateAlign16<[i32; 4]> = __SlateAlign16([1i32, 2i32, 3i32, 4i32]);
// CHECK-NEXT:     let d: __SlateAlign16<[i32; 4]> = __SlateAlign16([1i32, 2i32, 3i32, 4i32]);
// CHECK-NEXT:     let e: __SlateAlign16<[i32; 4]> = __SlateAlign16([1i32, 2i32, 3i32, 4i32]);
// CHECK-NEXT:     let mut f: __SlateAlign16<[i32; 4]> = __SlateAlign16([1i32, 2i32, 3i32, 4i32]);
// CHECK-NEXT:     let g: __SlateAlign16<[i32; 4]> = __SlateAlign16([1i32, 2i32, 3i32, 4i32]);
// CHECK-NEXT:     let mut h: __SlateAlign16<[i32; 4]> = __SlateAlign16([1i32, 2i32, 3i32, 4i32]);
// CHECK-NEXT:     let i: __SlateAlign16<[i32; 4]> = __SlateAlign16([1i32, 2i32, 3i32, 4i32]);
// CHECK-NEXT:     let j: __SlateAlign16<[i32; 4]> = __SlateAlign16([1i32, 2i32, 3i32, 4i32]);
// CHECK-NEXT:     let k: __SlateAlign16<[i32; 4]> = __SlateAlign16([1i32, 2i32, 3i32, 4i32]);
// CHECK-NEXT:     let l: __SlateAlign16<[i32; 4]> = __SlateAlign16([1i32, 2i32, 3i32, 4i32]);
// CHECK-NEXT:     let m: __SlateAlign16<[i32; 4]> = __SlateAlign16([1i32, 2i32, 3i32, 4i32]);
// CHECK-NEXT:     let pair: __SlateAlign16<[R; 2]> = __SlateAlign16(
// CHECK-NEXT:         [R { n: 1, m: 2 }, R { n: 3, m: 4 }],
// CHECK-NEXT:     );
// CHECK-NEXT:     let r: R = R { n: 1, m: 2 };
// CHECK-NEXT:     let r2: R = R { n: 3, m: 4 };
// CHECK-NEXT:     let r3: R = R { n: 5, m: 6 };
// CHECK-NEXT:     let r4: R = R { n: 7, m: 8 };
// CHECK-NEXT:     let r5: R = R { n: 9, m: 10 };
// CHECK-NEXT:     let x: i32 = 5;
// CHECK-NEXT:     let y: i32 = 6;
// CHECK-NEXT:     write_wide(f.0.as_mut_slice());
// CHECK-NEXT:     fill(h.0.as_mut_slice());
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%lld %lld %lld\n".as_ptr(),
// CHECK-NEXT:             cast(a.0.as_slice()),
// CHECK-NEXT:             cast_local(b.0.as_slice()),
// CHECK-NEXT:             cast_void(c.0.as_slice()),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe { fflush(core::ptr::null_mut()) };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%lld %lld %d\n".as_ptr(),
// CHECK-NEXT:             pass(d.0.as_slice()),
// CHECK-NEXT:             pass_void(e.0.as_slice()),
// CHECK-NEXT:             project(k.0.as_slice()),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe { fflush(core::ptr::null_mut()) };
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {} {} {}",
// CHECK-NEXT:         f.0[2],
// CHECK-NEXT:         copy(g.0.as_slice()),
// CHECK-NEXT:         h.0[3],
// CHECK-NEXT:         compare(i.0.as_slice(), j.0.as_slice())
// CHECK-NEXT:     );
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {} {}",
// CHECK-NEXT:         {
// CHECK-NEXT:             let [[T_0]] = core::mem::size_of::<[i32; 4]>() as u64;
// CHECK-NEXT:             copy_count(l.0.as_slice(), [[T_0]])
// CHECK-NEXT:         },
// CHECK-NEXT:         forward(m.0.as_slice()),
// CHECK-NEXT:         (field(pair.0.as_slice()) != 0) as i32
// CHECK-NEXT:     );
// CHECK-NEXT:     println!("{} {} {}", narrow_copy(&r), same_size(&x), narrower(&y));
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {} {} {}",
// CHECK-NEXT:         round_trip(&r2),
// CHECK-NEXT:         same_void(&r3),
// CHECK-NEXT:         first(&r4),
// CHECK-NEXT:         field_copy(&r5)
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
