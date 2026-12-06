#include <stdio.h>
#include <string.h>

struct width {
  unsigned char w;
  int first;
};

struct named {
  const char *name;
  unsigned char flags;
  struct width span;
};

static const struct width spans[4] = {{1, 0}, {2, 0x300}, {0, 0x1100}, {2, 0x2e80}};
struct width exported[2] = {{1, 1}, {2, 2}};
static const struct named names[2] = {{"alpha", 1, {3, 4}}, {"beta", 2}};
static struct width hashed = {7, 8};
static struct width empty;

static int span_sum(const struct width *table, int n) {
  int sum = 0;
  for (int i = 0; i < n; i++) sum += table[i].w * table[i].first;
  return sum;
}

static unsigned hash_bytes(const void *p, size_t n) {
  const unsigned char *bytes = p;
  unsigned h = 0;
  for (size_t i = 0; i < n; i++) h = h * 31 + bytes[i];
  return h;
}

static int counter(void) {
  static struct width state = {1};
  state.first += state.w;
  return state.first;
}

static int local_partial(int k) {
  struct named local = {"gamma", 3};
  local.span.first = k;
  return local.flags + local.span.w + local.span.first + (int)strlen(local.name);
}

int main(void) {
  empty.first = 5;
  counter();
  printf("%d %d %d %d %u %d %d %d\n", span_sum(spans, 4), span_sum(exported, 2),
         names[0].span.w + names[1].flags + (int)strlen(names[1].name), names[1].span.first,
         hash_bytes(&hashed, sizeof hashed), empty.first + empty.w, counter(), local_partial(4));
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct width {
// CHECK-NEXT:     w: u8,
// CHECK-NEXT:     first: i32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl width {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         w: 0u8,
// CHECK-NEXT:         first: 0i32,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct named {
// CHECK-NEXT:     name: *const i8,
// CHECK-NEXT:     flags: u8,
// CHECK-NEXT:     span: width,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl named {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         name: core::ptr::null(),
// CHECK-NEXT:         flags: 0u8,
// CHECK-NEXT:         span: width::ZERO,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlign16<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: static spans: __SlateAlign16<[width; 4]> = __SlateAlign16(
// CHECK-NEXT:     [
// CHECK-NEXT:         width { w: 1u8, first: 0i32 },
// CHECK-NEXT:         width { w: 2u8, first: 0x300i32 },
// CHECK-NEXT:         width { w: 0u8, first: 0x1100i32 },
// CHECK-NEXT:         width { w: 2u8, first: 0x2e80i32 },
// CHECK-NEXT:     ],
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: static mut exported: __SlateAlign16<[width; 2]> = __SlateAlign16(
// CHECK-NEXT:     [
// CHECK-NEXT:         {
// CHECK-NEXT:             let mut [[T_0:__t[0-9]+]]: width = unsafe { core::mem::zeroed() };
// CHECK-NEXT:             [[T_0]].w = 1u8;
// CHECK-NEXT:             [[T_0]].first = 1i32;
// CHECK-NEXT:             [[T_0]]
// CHECK-NEXT:         },
// CHECK-NEXT:         {
// CHECK-NEXT:             let mut [[T_1:__t[0-9]+]]: width = unsafe { core::mem::zeroed() };
// CHECK-NEXT:             [[T_1]].w = 2u8;
// CHECK-NEXT:             [[T_1]].first = 2i32;
// CHECK-NEXT:             [[T_1]]
// CHECK-NEXT:         },
// CHECK-NEXT:     ],
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: static names: __SlateAlign16<[named; 2]> = __SlateAlign16(
// CHECK-NEXT:     [
// CHECK-NEXT:         named {
// CHECK-NEXT:             name: c"alpha".as_ptr(),
// CHECK-NEXT:             flags: 1u8,
// CHECK-NEXT:             span: width { w: 3u8, first: 4i32 },
// CHECK-NEXT:         },
// CHECK-NEXT:         named {
// CHECK-NEXT:             name: c"beta".as_ptr(),
// CHECK-NEXT:             flags: 2u8,
// CHECK-NEXT:             ..named::ZERO
// CHECK-NEXT:         },
// CHECK-NEXT:     ],
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: static mut hashed: width = {
// CHECK-NEXT:     let mut [[T_0]]: width = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     [[T_0]].w = 7u8;
// CHECK-NEXT:     [[T_0]].first = 8i32;
// CHECK-NEXT:     [[T_0]]
// CHECK-NEXT: };
// CHECK-EMPTY:
// CHECK-NEXT: static mut empty: width = width::ZERO;
// CHECK-EMPTY:
// CHECK-NEXT: fn span_sum(table: *const width, n: i32) -> i32 {
// CHECK-NEXT:     let mut sum: i32 = 0;
// CHECK-NEXT:     for i in 0..n {
// CHECK-NEXT:         sum += unsafe {
// CHECK-NEXT:             ((*table.offset(i as isize)).w as i32) * (*table.offset(i as isize)).first
// CHECK-NEXT:         };
// CHECK-NEXT:     }
// CHECK-NEXT:     sum
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: use slate_support::strlen;
// CHECK-EMPTY:
// CHECK-NEXT: fn hash_bytes(p: *const (), n: u64) -> u32 {
// CHECK-NEXT:     let bytes: *const u8 = p as *const u8;
// CHECK-NEXT:     let mut h: u32 = 0;
// CHECK-NEXT:     for i in 0..n {
// CHECK-NEXT:         h = h.wrapping_mul(31).wrapping_add(unsafe { *bytes.add(i as usize) as u32 });
// CHECK-NEXT:     }
// CHECK-NEXT:     h
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn counter() -> i32 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         state.first += state.w as i32;
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe { state.first }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static mut state: width = width { w: 1u8, ..width::ZERO };
// CHECK-EMPTY:
// CHECK-NEXT: fn local_partial(k: i32) -> i32 {
// CHECK-NEXT:     let mut local: named = named {
// CHECK-NEXT:         name: c"gamma".as_ptr(),
// CHECK-NEXT:         flags: 3,
// CHECK-NEXT:         ..named::ZERO
// CHECK-NEXT:     };
// CHECK-NEXT:     local.span.first = k;
// CHECK-NEXT:     (local.flags as i32) + (local.span.w as i32) + local.span.first
// CHECK-NEXT:         + unsafe { (strlen(local.name as *const core::ffi::c_char) as u64) as i32 }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         empty.first = 5;
// CHECK-NEXT:     }
// CHECK-NEXT:     counter();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%d %d %d %d %u %d %d %d\n".as_ptr(),
// CHECK-NEXT:             span_sum(core::ptr::addr_of!(spans.0) as *const width, 4i32),
// CHECK-NEXT:             span_sum(core::ptr::addr_of_mut!(exported.0) as *const width, 2i32),
// CHECK-NEXT:             (names.0[0].span.w as i32) + (names.0[1].flags as i32)
// CHECK-NEXT:                 + ((strlen(names.0[1].name as *const core::ffi::c_char) as u64) as i32),
// CHECK-NEXT:             names.0[1].span.first,
// CHECK-NEXT:             hash_bytes(
// CHECK-NEXT:                 core::ptr::addr_of_mut!(hashed) as *const (),
// CHECK-NEXT:                 core::mem::size_of::<width>() as u64,
// CHECK-NEXT:             ),
// CHECK-NEXT:             empty.first + (empty.w as i32),
// CHECK-NEXT:             counter(),
// CHECK-NEXT:             local_partial(4i32),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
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
