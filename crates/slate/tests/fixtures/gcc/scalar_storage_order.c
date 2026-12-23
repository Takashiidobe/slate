#include <stdio.h>
#include <string.h>

#define BIG __attribute__((scalar_storage_order("big-endian")))
#define GET(p) ((p)->i)
#define BUMP(x) ((x)++)

enum color { RED, WIDE = 0x102 };
typedef int pair __attribute__((vector_size(8)));

struct native { int own; };

struct BIG scalars {
  int i;
  unsigned short us;
  long long ll;
  _Bool b;
  signed char c;
  enum color e;
  float f;
  double d;
  void *p;
  pair v;
  struct native n;
};

struct BIG arrays {
  short a[3];
  int m[2][2];
  float f[2];
};

struct BIG inner { short s[2]; };
struct BIG outer { int x; struct inner in[2]; _Complex float z; };
union BIG pun { unsigned u; unsigned char bytes[4]; unsigned short half[2]; };

struct scalars global = {.i = 0x01020304, .us = 0x0506, .f = 1.5f, .d = -2.0,
                         .e = WIDE, .c = 7, .n = {9}};
struct arrays filled = {{1, 2, 3}, {{4, 5}, {6, 7}}, {0.5f, 1.0f}};
struct outer nested = {1, {{{2, 3}}, {{4, 5}}}, 1.0f};

static void dump(const char *name, const void *p, size_t n) {
  const unsigned char *bytes = p;
  printf("%s:", name);
  for (size_t i = 0; i < n; i++)
    printf(" %02x", bytes[i]);
  printf("\n");
}

static int calls;
static struct scalars *once(struct scalars *s) {
  calls++;
  return s;
}

static struct scalars make(int i) {
  struct scalars s;
  memset(&s, 0, sizeof s);
  s.i = i;
  s.us = i;
  return s;
}

static int sum(const struct arrays *a, int n) {
  int total = 0;
  for (int i = 0; i < n; i++)
    total += a->a[i];
  return total;
}

static void scalars(void) {
  struct scalars s = make(0x0a0b0c0d);
  dump("made", &s, sizeof s);
  s.p = &s;
  printf("pointer %d\n", s.p == &s);
  s.p = 0;
  s.ll = -2;
  s.b = 5;
  s.c = -3;
  s.e = WIDE;
  s.f = 0.25f;
  s.d = 1e10;
  s.v = (pair){3, 4};
  s.n.own = 11;
  dump("stored", &s, sizeof s);
  printf("%x %x %lld %d %d %d %g %g %d %d\n", s.i, s.us, s.ll, s.b, s.c, s.e,
         s.f, s.d, s.v[1], s.n.own);
  s.i += 0x100;
  s.us -= 1;
  s.ll *= 16;
  s.f *= 3;
  s.d /= 4;
  int chained = s.i = s.us = 0x12345;
  int before = s.i++;
  int after = ++s.i;
  int narrowed = (s.us += 0xffff);
  printf("%x %d %d %x %x\n", chained, after - before, s.i, narrowed, s.us);
  once(&s)->i -= 7;
  once(&s)->i--;
  printf("calls %d\n", calls);
  BUMP(s.i);
  BUMP(s.us);
  printf("%d %d %d\n", GET(&s), s.i ? 1 : 0, (s.i = 0, s.i) ? 1 : 0);
  for (s.i = 0; s.i < 3; s.i++)
    s.ll += s.i;
  printf("%d %lld\n", s.i, s.ll);
  volatile struct scalars vol = s;
  vol.i |= 0xf0;
  printf("%x\n", vol.i);
}

static void arrays(int i) {
  struct arrays a = filled;
  a.a[i] += 0x100;
  a.a[0]++;
  a.m[i][0] = a.m[0][i] * 2;
  a.f[i] = a.f[0] + 2;
  dump("array", &a, sizeof a);
  printf("%d %d %d %g\n", sum(&a, 3), a.m[1][0], a.a[1], a.f[1]);
  for (int k = 0; k < 3; k++)
    a.a[k] = k + 1;
  dump("filled", a.a, sizeof a.a);
  struct outer o = nested;
  o.in[i].s[i] = 0x55;
  o.z += 2;
  __imag__ o.z = 3;
  dump("nested", &o, sizeof o);
  printf("%d %g %g\n", o.in[1].s[1], __real__ o.z, __imag__ o.z);
  union pun u = {.u = 0x01020304};
  printf("%x %x %x\n", u.bytes[0], u.half[0], u.half[1]);
  u.half[1] = 0xbeef;
  printf("%x\n", u.u);
  struct scalars copy = (struct scalars){.i = 5, .d = 2.5};
  struct scalars other = copy;
  printf("%d %g %d\n", other.i, other.d, ((struct scalars){.i = 6}).i);
}

int main(void) {
  dump("global", &global, sizeof global);
  dump("arrays", &filled, sizeof filled);
  dump("outer", &nested, sizeof nested);
  scalars();
  arrays(1);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(portable_simd)]
// CHECK-NEXT: #![feature(simd_ffi)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! BUMP {
// CHECK-NEXT:     ($x:expr) => {
// CHECK-NEXT:         $x = ($x.swap_bytes() + 1).swap_bytes();
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! BUMP__2 {
// CHECK-NEXT:     ($x:expr) => {
// CHECK-NEXT:         $x = ((($x.swap_bytes() as i32) + 1) as u16).swap_bytes();
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! GET {
// CHECK-NEXT:     ($p:expr) => {
// CHECK-NEXT:         unsafe { (*$p).i.swap_bytes() }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct native {
// CHECK-NEXT:     own: i32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct scalars {
// CHECK-NEXT:     i: i32,
// CHECK-NEXT:     us: u16,
// CHECK-NEXT:     ll: i64,
// CHECK-NEXT:     b: bool,
// CHECK-NEXT:     c: i8,
// CHECK-NEXT:     e: u32,
// CHECK-NEXT:     f: f32,
// CHECK-NEXT:     d: f64,
// CHECK-NEXT:     p: *mut (),
// CHECK-NEXT:     v: core::simd::Simd<i32, 2>,
// CHECK-NEXT:     n: native,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct arrays {
// CHECK-NEXT:     a: [i16; 3],
// CHECK-NEXT:     m: {{\[\[}}i32; 2]; 2],
// CHECK-NEXT:     f: [f32; 2],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct inner {
// CHECK-NEXT:     s: [i16; 2],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct outer {
// CHECK-NEXT:     x: i32,
// CHECK-NEXT:     r#in: [inner; 2],
// CHECK-NEXT:     z: num_complex::Complex<f32>,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: union pun {
// CHECK-NEXT:     u: u32,
// CHECK-NEXT:     bytes: [u8; 4],
// CHECK-NEXT:     half: [u16; 2],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: const WIDE: u32 = 258;
// CHECK-EMPTY:
// CHECK-NEXT: static mut global: scalars = {
// CHECK-NEXT:     let mut [[T_0:__t[0-9]+]]: scalars = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     [[T_0]].i = 0x01020304i32.swap_bytes();
// CHECK-NEXT:     [[T_0]].us = 0x0506u16.swap_bytes();
// CHECK-NEXT:     [[T_0]].c = 7i8;
// CHECK-NEXT:     [[T_0]].e = WIDE.swap_bytes();
// CHECK-NEXT:     [[T_0]].f = f32::from_bits(1.5f32.to_bits().swap_bytes());
// CHECK-NEXT:     [[T_0]].d = f64::from_bits((-2.0f64).to_bits().swap_bytes());
// CHECK-NEXT:     [[T_0]].n = native { own: 9i32 };
// CHECK-NEXT:     [[T_0]]
// CHECK-NEXT: };
// CHECK-EMPTY:
// CHECK-NEXT: static mut filled: arrays = {
// CHECK-NEXT:     let mut [[T_0]]: arrays = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     [[T_0]].a = [1i16.swap_bytes(), 2i16.swap_bytes(), 3i16.swap_bytes()];
// CHECK-NEXT:     [[T_0]].m = [
// CHECK-NEXT:         [4i32.swap_bytes(), 5i32.swap_bytes()],
// CHECK-NEXT:         [6i32.swap_bytes(), 7i32.swap_bytes()],
// CHECK-NEXT:     ];
// CHECK-NEXT:     [[T_0]].f = [
// CHECK-NEXT:         f32::from_bits(0.5f32.to_bits().swap_bytes()),
// CHECK-NEXT:         f32::from_bits(1.0f32.to_bits().swap_bytes()),
// CHECK-NEXT:     ];
// CHECK-NEXT:     [[T_0]]
// CHECK-NEXT: };
// CHECK-EMPTY:
// CHECK-NEXT: static mut nested: outer = outer {
// CHECK-NEXT:     x: 1i32.swap_bytes(),
// CHECK-NEXT:     r#in: [
// CHECK-NEXT:         inner {
// CHECK-NEXT:             s: [2i16.swap_bytes(), 3i16.swap_bytes()],
// CHECK-NEXT:         },
// CHECK-NEXT:         inner {
// CHECK-NEXT:             s: [4i16.swap_bytes(), 5i16.swap_bytes()],
// CHECK-NEXT:         },
// CHECK-NEXT:     ],
// CHECK-NEXT:     z: {
// CHECK-NEXT:         let [[T_0]] = num_complex::Complex {
// CHECK-NEXT:             re: 1.0f32,
// CHECK-NEXT:             im: 0.0,
// CHECK-NEXT:         };
// CHECK-NEXT:         num_complex::Complex {
// CHECK-NEXT:             re: f32::from_bits([[T_0]].re.to_bits().swap_bytes()),
// CHECK-NEXT:             im: f32::from_bits([[T_0]].im.to_bits().swap_bytes()),
// CHECK-NEXT:         }
// CHECK-NEXT:     },
// CHECK-NEXT: };
// CHECK-EMPTY:
// CHECK-NEXT: fn dump(name: *const i8, p: *const (), n: u64) {
// CHECK-NEXT:     let bytes: *const u8 = p as *const u8;
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%s:".as_ptr(), name) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     for i in 0..n {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(c" %02x".as_ptr(), *bytes.add(i as usize) as i32)
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("");
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static mut calls: i32 = unsafe { core::mem::zeroed() };
// CHECK-EMPTY:
// CHECK-NEXT: fn once(s: *mut scalars) -> *mut scalars {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         calls += 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     s
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn make(i: i32) -> scalars {
// CHECK-NEXT:     let mut s: scalars = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_bytes(core::ptr::addr_of_mut!(s) as *mut u8, 0u8, 64 as usize)
// CHECK-NEXT:     };
// CHECK-NEXT:     s.i = i.swap_bytes();
// CHECK-NEXT:     s.us = (i as u16).swap_bytes();
// CHECK-NEXT:     return s;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn sum(a: &arrays, n: i32) -> i32 {
// CHECK-NEXT:     let mut total: i32 = 0;
// CHECK-NEXT:     for i in 0..n {
// CHECK-NEXT:         total += unsafe { (*(*a).a.as_ptr().offset(i as isize)).swap_bytes() as i32 };
// CHECK-NEXT:     }
// CHECK-NEXT:     total
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn scalars() {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0:__slate_compound_[0-9]+]]: core::simd::Simd<i32, 2> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut s: scalars = make(0x0a0b0c0d);
// CHECK-NEXT:     dump(c"made".as_ptr(), core::ptr::addr_of_mut!(s) as *const (), 64u64);
// CHECK-NEXT:     s.p = core::ptr::addr_of_mut!(s) as *mut ();
// CHECK-NEXT:     println!("pointer {}", (s.p == (core::ptr::addr_of_mut!(s) as *mut ())) as i32);
// CHECK-NEXT:     s.p = core::ptr::null_mut::<()>();
// CHECK-NEXT:     s.ll = (-2i64).swap_bytes();
// CHECK-NEXT:     s.b = true;
// CHECK-NEXT:     s.c = -3;
// CHECK-NEXT:     s.e = WIDE.swap_bytes();
// CHECK-NEXT:     s.f = f32::from_bits(0.25f32.to_bits().swap_bytes());
// CHECK-NEXT:     s.d = f64::from_bits(1e10f64.to_bits().swap_bytes());
// CHECK-NEXT:     s.v = unsafe {
// CHECK-NEXT:         *{
// CHECK-NEXT:             [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array([3i32, 4i32]);
// CHECK-NEXT:             core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT:     s.n.own = 11;
// CHECK-NEXT:     dump(c"stored".as_ptr(), core::ptr::addr_of_mut!(s) as *const (), 64u64);
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%x %x %lld %d %d %d %g %g %d %d\n".as_ptr(),
// CHECK-NEXT:             s.i.swap_bytes(),
// CHECK-NEXT:             s.us.swap_bytes() as i32,
// CHECK-NEXT:             s.ll.swap_bytes(),
// CHECK-NEXT:             s.b as i32,
// CHECK-NEXT:             s.c as i32,
// CHECK-NEXT:             s.e.swap_bytes(),
// CHECK-NEXT:             f32::from_bits(s.f.to_bits().swap_bytes()) as f64,
// CHECK-NEXT:             f64::from_bits(s.d.to_bits().swap_bytes()),
// CHECK-NEXT:             s.v[1],
// CHECK-NEXT:             s.n.own,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     s.i = (s.i.swap_bytes() + 0x100).swap_bytes();
// CHECK-NEXT:     s.us = (((s.us.swap_bytes() as i32) - 1) as u16).swap_bytes();
// CHECK-NEXT:     s.ll = (s.ll.swap_bytes() * 16).swap_bytes();
// CHECK-NEXT:     s.f = f32::from_bits(
// CHECK-NEXT:         (f32::from_bits(s.f.to_bits().swap_bytes()) * (3i32 as f32))
// CHECK-NEXT:             .to_bits()
// CHECK-NEXT:             .swap_bytes(),
// CHECK-NEXT:     );
// CHECK-NEXT:     s.d = f64::from_bits(
// CHECK-NEXT:         (f64::from_bits(s.d.to_bits().swap_bytes()) / (4i32 as f64))
// CHECK-NEXT:             .to_bits()
// CHECK-NEXT:             .swap_bytes(),
// CHECK-NEXT:     );
// CHECK-NEXT:     s.us = 9029u16.swap_bytes();
// CHECK-NEXT:     s.i = 9029i32.swap_bytes();
// CHECK-NEXT:     let chained: i32 = 9029;
// CHECK-NEXT:     let [[V_0:__v[0-9]+]]: i32 = s.i.swap_bytes();
// CHECK-NEXT:     s.i = ([[V_0]] + 1).swap_bytes();
// CHECK-NEXT:     let before: i32 = [[V_0]];
// CHECK-NEXT:     let [[V_1:__v[0-9]+]]: i32 = s.i.swap_bytes() + 1;
// CHECK-NEXT:     s.i = [[V_1]].swap_bytes();
// CHECK-NEXT:     let after: i32 = [[V_1]];
// CHECK-NEXT:     let [[V_2:__v[0-9]+]]: u16 = ((s.us.swap_bytes() as i32) + 0xffff) as u16;
// CHECK-NEXT:     s.us = [[V_2]].swap_bytes();
// CHECK-NEXT:     let narrowed: i32 = [[V_2]] as i32;
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%x %d %d %x %x\n".as_ptr(),
// CHECK-NEXT:             chained,
// CHECK-NEXT:             after - before,
// CHECK-NEXT:             s.i.swap_bytes(),
// CHECK-NEXT:             narrowed,
// CHECK-NEXT:             s.us.swap_bytes() as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let [[V_3:__v[0-9]+]]: *mut scalars = once(core::ptr::addr_of_mut!(s));
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (*[[V_3]]).i = ((*[[V_3]]).i.swap_bytes() - 7).swap_bytes();
// CHECK-NEXT:     }
// CHECK-NEXT:     let [[V_4:__v[0-9]+]]: *mut scalars = once(core::ptr::addr_of_mut!(s));
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (*[[V_4]]).i = ((*[[V_4]]).i.swap_bytes() - 1).swap_bytes();
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("calls {}", unsafe { calls });
// CHECK-NEXT:     BUMP!(s.i);
// CHECK-NEXT:     BUMP__2!(s.us);
// CHECK-NEXT:     s.i = 0;
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {} {}",
// CHECK-NEXT:         GET!(core::ptr::addr_of_mut!(s)),
// CHECK-NEXT:         (s.i.swap_bytes() != 0) as i32,
// CHECK-NEXT:         (s.i.swap_bytes() != 0) as i32
// CHECK-NEXT:     );
// CHECK-NEXT:     s.i = 0;
// CHECK-NEXT:     while s.i.swap_bytes() < 3 {
// CHECK-NEXT:         s.ll = (s.ll.swap_bytes() + (s.i.swap_bytes() as i64)).swap_bytes();
// CHECK-NEXT:         s.i = (s.i.swap_bytes() + 1).swap_bytes();
// CHECK-NEXT:     }
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"%d %lld\n".as_ptr(), s.i.swap_bytes(), s.ll.swap_bytes())
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let mut vol: scalars = s;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_volatile(
// CHECK-NEXT:             core::ptr::addr_of_mut!(vol.i),
// CHECK-NEXT:             (core::ptr::read_volatile(core::ptr::addr_of!(vol.i)).swap_bytes() | 0xf0)
// CHECK-NEXT:                 .swap_bytes(),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%x\n".as_ptr(),
// CHECK-NEXT:             core::ptr::read_volatile(core::ptr::addr_of!(vol.i)).swap_bytes(),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn arrays(i: i32) {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_1:__slate_compound_[0-9]+]]: scalars = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_2:__slate_compound_[0-9]+]]: scalars = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut a: arrays = unsafe { filled };
// CHECK-NEXT:     a.a[i as usize] = (((a.a[i as usize].swap_bytes() as i32) + 0x100) as i16)
// CHECK-NEXT:         .swap_bytes();
// CHECK-NEXT:     a.a[0] = (((a.a[0].swap_bytes() as i32) + 1) as i16).swap_bytes();
// CHECK-NEXT:     a.m[i as usize][0] = (a.m[0][i as usize].swap_bytes() * 2).swap_bytes();
// CHECK-NEXT:     a.f[i as usize] = f32::from_bits(
// CHECK-NEXT:         (f32::from_bits(a.f[0].to_bits().swap_bytes()) + (2i32 as f32))
// CHECK-NEXT:             .to_bits()
// CHECK-NEXT:             .swap_bytes(),
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"array".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(a) as *const (),
// CHECK-NEXT:         core::mem::size_of::<arrays>() as u64,
// CHECK-NEXT:     );
// CHECK-NEXT:     let [[V_5:__v[0-9]+]]: f64 = f32::from_bits(a.f[1].to_bits().swap_bytes()) as f64;
// CHECK-NEXT:     let [[V_0]]: i32 = a.a[1].swap_bytes() as i32;
// CHECK-NEXT:     let [[V_1]]: i32 = a.m[1][0].swap_bytes();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"%d %d %d %g\n".as_ptr(), sum(&a, 3), [[V_1]], [[V_0]], [[V_5]])
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     for k in 0i32..3i32 {
// CHECK-NEXT:         a.a[k as usize] = ((k + 1) as i16).swap_bytes();
// CHECK-NEXT:     }
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"filled".as_ptr(),
// CHECK-NEXT:         a.a.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[i16; 3]>() as u64,
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut o: outer = unsafe { nested };
// CHECK-NEXT:     o.r#in[i as usize].s[i as usize] = 0x55i16.swap_bytes();
// CHECK-NEXT:     o.z = {
// CHECK-NEXT:         let [[T_1:__t[0-9]+]] = ({
// CHECK-NEXT:             let [[T_0]] = o.z;
// CHECK-NEXT:             num_complex::Complex {
// CHECK-NEXT:                 re: f32::from_bits([[T_0]].re.to_bits().swap_bytes()),
// CHECK-NEXT:                 im: f32::from_bits([[T_0]].im.to_bits().swap_bytes()),
// CHECK-NEXT:             }
// CHECK-NEXT:         }) + (2i32 as f32);
// CHECK-NEXT:         num_complex::Complex {
// CHECK-NEXT:             re: f32::from_bits([[T_1]].re.to_bits().swap_bytes()),
// CHECK-NEXT:             im: f32::from_bits([[T_1]].im.to_bits().swap_bytes()),
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT:     o.z.im = f32::from_bits((3i32 as f32).to_bits().swap_bytes());
// CHECK-NEXT:     dump(c"nested".as_ptr(), core::ptr::addr_of_mut!(o) as *const (), 20u64);
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%d %g %g\n".as_ptr(),
// CHECK-NEXT:             o.r#in[1].s[1].swap_bytes() as i32,
// CHECK-NEXT:             f32::from_bits(o.z.re.to_bits().swap_bytes()) as f64,
// CHECK-NEXT:             f32::from_bits(o.z.im.to_bits().swap_bytes()) as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let mut u: pun = pun {
// CHECK-NEXT:         u: 0x01020304u32.swap_bytes(),
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%x %x %x\n".as_ptr(),
// CHECK-NEXT:             u.bytes[0] as i32,
// CHECK-NEXT:             u.half[0].swap_bytes() as i32,
// CHECK-NEXT:             u.half[1].swap_bytes() as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         u.half[1] = 48879u16.swap_bytes();
// CHECK-NEXT:     }
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%x\n".as_ptr(), u.u.swap_bytes()) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let copy: scalars = unsafe {
// CHECK-NEXT:         *{
// CHECK-NEXT:             [[SLATE_COMPOUND_1]] = {
// CHECK-NEXT:                 let mut [[T_2:__t[0-9]+]]: scalars = core::mem::zeroed();
// CHECK-NEXT:                 [[T_2]].i = 5i32.swap_bytes();
// CHECK-NEXT:                 [[T_2]].d = f64::from_bits(2.5f64.to_bits().swap_bytes());
// CHECK-NEXT:                 [[T_2]]
// CHECK-NEXT:             };
// CHECK-NEXT:             core::ptr::addr_of_mut!([[SLATE_COMPOUND_1]])
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT:     let other: scalars = copy;
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%d %g %d\n".as_ptr(),
// CHECK-NEXT:             other.i.swap_bytes(),
// CHECK-NEXT:             f64::from_bits(other.d.to_bits().swap_bytes()),
// CHECK-NEXT:             (*{
// CHECK-NEXT:                     [[SLATE_COMPOUND_2]] = {
// CHECK-NEXT:                         let mut [[T_3:__t[0-9]+]]: scalars = core::mem::zeroed();
// CHECK-NEXT:                         [[T_3]].i = 6i32.swap_bytes();
// CHECK-NEXT:                         [[T_3]]
// CHECK-NEXT:                     };
// CHECK-NEXT:                     core::ptr::addr_of_mut!([[SLATE_COMPOUND_2]])
// CHECK-NEXT:                 }).i
// CHECK-NEXT:                 .swap_bytes(),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     dump(c"global".as_ptr(), core::ptr::addr_of_mut!(global) as *const (), 64u64);
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"arrays".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(filled) as *const (),
// CHECK-NEXT:         core::mem::size_of::<arrays>() as u64,
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(c"outer".as_ptr(), core::ptr::addr_of_mut!(nested) as *const (), 20u64);
// CHECK-NEXT:     scalars();
// CHECK-NEXT:     arrays(1);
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
