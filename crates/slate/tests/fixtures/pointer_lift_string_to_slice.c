#include <stdio.h>
#include <string.h>

static int sum(const char *t, int len) {
  int s = 0;
  for (int i = 0; i < len; i++)
    s += t[i];
  return s;
}

static int measured(const char *t) { return sum(t, (int)strlen(t)); }

static int ends(const char *t) { return t[0] + t[1]; }

static int guarded(const char *t) { return strlen(t) > 1 ? ends(t) : 0; }

static int inner(const char *t) { return t[0] - t[1]; }

static int forwards(const char *t) { return inner(t); }

static int copied(const char *t) {
  const char *u = t;
  return strlen(u) > 1 ? forwards(u) : 0;
}

static int first(const char *t) { return *t; }

static int checked(const char *t) { return strlen(t) ? first(t) : 0; }

int uncalled(const char *t) { return strlen(t) > 1 ? t[1] + ends(t) : 0; }

static int pair(const char *t) { return t[0] * t[1]; }

static const char *longer(const char *s) { return strlen(s) > 1 ? s : s; }

static const char *same(const char *s) { return strlen(s) ? s : s; }

int main(void) {
  char word[4] = "abc";
  char other[4] = "xyz";
  const char *tail = longer(other);
  const char *head = same(other);
  printf("%d %d\n", tail[0] + tail[1], *head);
  printf("%d %d\n", measured(word), guarded(word));
  printf("%d %d\n", copied(word), checked(word));
  printf("%d\n", pair(word));
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: use slate_support::strlen;
// CHECK-EMPTY:
// CHECK-NEXT: fn sum(t: *const i8, len: i32) -> i32 {
// CHECK-NEXT:     let mut s: i32 = 0;
// CHECK-NEXT:     for i in 0..len {
// CHECK-NEXT:         s += unsafe { *t.offset(i as isize) as i32 };
// CHECK-NEXT:     }
// CHECK-NEXT:     s
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn measured(t: *const i8) -> i32 {
// CHECK-NEXT:     sum(t, unsafe { (strlen(t as *const core::ffi::c_char) as u64) as i32 })
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn ends(t: *const i8) -> i32 {
// CHECK-NEXT:     unsafe { (*t.add(0) as i32) + (*t.add(1) as i32) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn guarded(t: *const i8) -> i32 {
// CHECK-NEXT:     let [[V_0:__v[0-9]+]]: i32 = if (unsafe { strlen(t as *const core::ffi::c_char) as u64 }) > 1 {
// CHECK-NEXT:         ends(t)
// CHECK-NEXT:     } else {
// CHECK-NEXT:         0
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_0]]
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn inner(t: *const i8) -> i32 {
// CHECK-NEXT:     unsafe { (*t.add(0) as i32) - (*t.add(1) as i32) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn forwards(t: *const i8) -> i32 {
// CHECK-NEXT:     inner(t)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn copied(t: *const i8) -> i32 {
// CHECK-NEXT:     let u: *const i8 = t;
// CHECK-NEXT:     let [[V_0]]: i32 = if (unsafe { strlen(u as *const core::ffi::c_char) as u64 }) > 1 {
// CHECK-NEXT:         forwards(u)
// CHECK-NEXT:     } else {
// CHECK-NEXT:         0
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_0]]
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn first(t: &i8) -> i32 {
// CHECK-NEXT:     *t as i32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn checked(t: *const i8) -> i32 {
// CHECK-NEXT:     let [[V_0]]: i32 = if (unsafe { strlen(t as *const core::ffi::c_char) as u64 }) != 0 {
// CHECK-NEXT:         first(unsafe { &(*t) })
// CHECK-NEXT:     } else {
// CHECK-NEXT:         0
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_0]]
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn uncalled(t: *const i8) -> i32 {
// CHECK-NEXT:     let [[V_0]]: i32 = if (unsafe { strlen(t as *const core::ffi::c_char) as u64 }) > 1 {
// CHECK-NEXT:         (unsafe { *t.add(1) as i32 }) + ends(t)
// CHECK-NEXT:     } else {
// CHECK-NEXT:         0
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_0]]
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn pair(t: &[i8]) -> i32 {
// CHECK-NEXT:     (t[0] as i32) * (t[1] as i32)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn longer(s: *const i8) -> *const i8 {
// CHECK-NEXT:     if (unsafe { strlen(s as *const core::ffi::c_char) as u64 }) > 1 { s } else { s }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn same(s: *const i8) -> *const i8 {
// CHECK-NEXT:     if (unsafe { strlen(s as *const core::ffi::c_char) as u64 }) != 0 { s } else { s }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut word: [i8; 4] = slate_support::__slate_chars(b"abc\0");
// CHECK-NEXT:     let mut other: [i8; 4] = slate_support::__slate_chars(b"xyz\0");
// CHECK-NEXT:     let tail: *const i8 = longer(other.as_mut_ptr() as *const i8);
// CHECK-NEXT:     let head: *const i8 = same(other.as_mut_ptr() as *const i8);
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {}",
// CHECK-NEXT:         unsafe { (*tail.add(0) as i32) + (*tail.add(1) as i32) },
// CHECK-NEXT:         unsafe { *head as i32 }
// CHECK-NEXT:     );
// CHECK-NEXT:     let __slate_printf_arg0 = measured(word.as_mut_ptr() as *const i8);
// CHECK-NEXT:     let __slate_printf_arg1 = guarded(word.as_mut_ptr() as *const i8);
// CHECK-NEXT:     println!("{} {}", __slate_printf_arg0, __slate_printf_arg1);
// CHECK-NEXT:     let __slate_printf_arg0 = copied(word.as_mut_ptr() as *const i8);
// CHECK-NEXT:     let __slate_printf_arg1 = checked(word.as_mut_ptr() as *const i8);
// CHECK-NEXT:     println!("{} {}", __slate_printf_arg0, __slate_printf_arg1);
// CHECK-NEXT:     println!("{}", pair(word.as_slice()));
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
