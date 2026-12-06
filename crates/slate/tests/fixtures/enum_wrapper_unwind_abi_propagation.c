#include <setjmp.h>
#include <stdio.h>

enum Status { STATUS_OK, STATUS_FAIL };
typedef enum Status Processor(int x);
typedef void        Callback(int x);

struct Dispatcher {
  Processor *run;
};

static jmp_buf   env;
static int       failures = 0;
static Callback *g_callback;

static enum Status risky(int x) {
  if (x == 3) {
    longjmp(env, 1);
  }
  return STATUS_OK;
}

static void panicky_callback(int x) {
  if (x == 2) {
    longjmp(env, 1);
  }
  printf("callback %d\n", x);
}

static enum Status content_like(int x) {
  g_callback(x);
  return STATUS_OK;
}

int main(void) {
  struct Dispatcher d;
  g_callback = panicky_callback;

  d.run = risky;
  for (int i = 0; i < 5; i++) {
    if (setjmp(env)) {
      failures++;
      printf("recovered risky %d\n", i);
      continue;
    }
    d.run(i);
  }

  d.run = content_like;
  for (int i = 0; i < 5; i++) {
    if (setjmp(env)) {
      failures++;
      printf("recovered content_like %d\n", i);
      continue;
    }
    d.run(i);
  }

  printf("failures=%d\n", failures);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "C" {
// CHECK-NEXT:     fn _setjmp([[ARG_0:arg[0-9]+]]: *mut __jmp_buf_tag) -> i32;
// CHECK-NEXT:     fn longjmp([[ARG_0]]: *mut __jmp_buf_tag, [[ARG_1:arg[0-9]+]]: i32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord___sigset_t_h_5 {
// CHECK-NEXT:     __val: [u64; 16],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __jmp_buf_tag {
// CHECK-NEXT:     __jmpbuf: [i64; 8],
// CHECK-NEXT:     __mask_was_saved: i32,
// CHECK-NEXT:     __saved_mask: __SlateRecord___sigset_t_h_5,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct Dispatcher {
// CHECK-NEXT:     run: Option<unsafe extern "C-unwind" fn(i32) -> u32>,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl Dispatcher {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         run: None,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: const STATUS_OK: u32 = 0;
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlign16<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: static mut env: __SlateAlign16<[__jmp_buf_tag; 1]> = __SlateAlign16(
// CHECK-NEXT:     unsafe { core::mem::zeroed() },
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: static mut failures: i32 = 0;
// CHECK-EMPTY:
// CHECK-NEXT: static mut g_callback: Option<unsafe extern "C-unwind" fn(i32)> = unsafe {
// CHECK-NEXT:     core::mem::zeroed()
// CHECK-NEXT: };
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(link_section = ".text.slate_distinct.main.risky")]
// CHECK-NEXT: extern "C-unwind" fn risky(x: i32) -> u32 {
// CHECK-NEXT:     if x == 3 {
// CHECK-NEXT:         unsafe { longjmp(core::ptr::addr_of_mut!(env.0) as *mut __jmp_buf_tag, 1i32) };
// CHECK-NEXT:         unsafe { core::hint::unreachable_unchecked() };
// CHECK-NEXT:     }
// CHECK-NEXT:     STATUS_OK
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: extern "C-unwind" fn panicky_callback(x: i32) {
// CHECK-NEXT:     if x == 2 {
// CHECK-NEXT:         unsafe { longjmp(core::ptr::addr_of_mut!(env.0) as *mut __jmp_buf_tag, 1i32) };
// CHECK-NEXT:         unsafe { core::hint::unreachable_unchecked() };
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("callback {}", x);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(link_section = ".text.slate_distinct.main.content_like")]
// CHECK-NEXT: extern "C-unwind" fn content_like(x: i32) -> u32 {
// CHECK-NEXT:     unsafe { g_callback.unwrap()(x) };
// CHECK-NEXT:     STATUS_OK
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut d: Dispatcher = Dispatcher::ZERO;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         g_callback = Some(panicky_callback);
// CHECK-NEXT:     }
// CHECK-NEXT:     d.run = Some(risky);
// CHECK-NEXT:     for i in 0i32..5i32 {
// CHECK-NEXT:         if (unsafe { _setjmp(core::ptr::addr_of_mut!(env.0) as *mut __jmp_buf_tag) })
// CHECK-NEXT:             != 0 {
// CHECK-NEXT:             unsafe {
// CHECK-NEXT:                 failures += 1;
// CHECK-NEXT:             }
// CHECK-NEXT:             println!("recovered risky {}", i);
// CHECK-NEXT:             continue;
// CHECK-NEXT:         }
// CHECK-NEXT:         unsafe { d.run.unwrap()(i) };
// CHECK-NEXT:     }
// CHECK-NEXT:     d.run = Some(content_like);
// CHECK-NEXT:     for i in 0i32..5i32 {
// CHECK-NEXT:         if (unsafe { _setjmp(core::ptr::addr_of_mut!(env.0) as *mut __jmp_buf_tag) })
// CHECK-NEXT:             != 0 {
// CHECK-NEXT:             unsafe {
// CHECK-NEXT:                 failures += 1;
// CHECK-NEXT:             }
// CHECK-NEXT:             println!("recovered content_like {}", i);
// CHECK-NEXT:             continue;
// CHECK-NEXT:         }
// CHECK-NEXT:         unsafe { d.run.unwrap()(i) };
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("failures={}", unsafe { failures });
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
