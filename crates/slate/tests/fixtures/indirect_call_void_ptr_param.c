#include <stdio.h>

struct Data {
  int value;
};

static void process(int flag, void (*handler)(const void *, int),
                    struct Data *d) {
  if (flag) {
    static const char c = '\0';
    handler(&c, 0);
    return;
  }
  handler(d, 42);
}

static void print_handler(const void *p, int extra) {
  if (extra == 0) {
    const char *c = (const char *)p;
    printf("zero %d\n", *c);
    return;
  }
  const struct Data *d = (const struct Data *)p;
  printf("%d %d\n", d->value, extra);
}

int main(void) {
  struct Data d = {7};
  process(1, print_handler, &d);
  process(0, print_handler, &d);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct Data {
// CHECK-NEXT:     value: i32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn process(
// CHECK-NEXT:     flag: i32,
// CHECK-NEXT:     handler: Option<unsafe extern "C-unwind" fn(*const (), i32)>,
// CHECK-NEXT:     d: *mut Data,
// CHECK-NEXT: ) {
// CHECK-NEXT:     if flag != 0 {
// CHECK-NEXT:         unsafe { handler.unwrap()(core::ptr::addr_of!(c) as *const (), 0i32) };
// CHECK-NEXT:         return;
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe { handler.unwrap()(d as *const (), 42i32) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static c: i8 = b'\0' as i8;
// CHECK-EMPTY:
// CHECK-NEXT: extern "C-unwind" fn print_handler(p: *const (), extra: i32) {
// CHECK-NEXT:     if extra == 0 {
// CHECK-NEXT:         let c__0: *const i8 = p as *const i8;
// CHECK-NEXT:         println!("zero {}", unsafe { *c__0 as i32 });
// CHECK-NEXT:         return;
// CHECK-NEXT:     }
// CHECK-NEXT:     let d: *const Data = p as *const Data;
// CHECK-NEXT:     println!("{} {}", unsafe { (*d).value }, extra);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut d: Data = Data { value: 7 };
// CHECK-NEXT:     process(1i32, Some(print_handler), core::ptr::addr_of_mut!(d));
// CHECK-NEXT:     process(0i32, Some(print_handler), core::ptr::addr_of_mut!(d));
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
