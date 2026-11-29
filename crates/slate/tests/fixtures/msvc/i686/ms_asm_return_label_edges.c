/* { dg-options "/Zc:preprocessor" } */
void abort(void);

static void check(int got, int want) {
  if (got != want)
    abort();
}

static int asm_goto_to_end(int value) {
  __asm {
    mov eax, value
    cmp eax, 10
    jg done
  }
  return 5;
done:;
}

static int entry_label_to_end(int value) {
  if (value > 3)
    goto inside;
  return 1;
  __asm {
    mov eax, 7
  inside:
    mov eax, value
  }
}

static int entry_label_returns(int value) {
  if (value > 3)
    goto inside;
  return 1;
  __asm {
    mov value, 7
  inside:
    add value, 2
  }
  return value;
}

int main(void) {
  check(asm_goto_to_end(4), 5);
  check(asm_goto_to_end(40), 40);
  check(entry_label_to_end(2), 1);
  check(entry_label_to_end(9), 9);
  check(entry_label_returns(2), 1);
  check(entry_label_returns(9), 11);
  return 0;
}

// SLATE-FILECHECK-BEGIN i686-pc-windows-msvc
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(asm_goto_with_outputs)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: mod __slate_oldnames {
// CHECK-NEXT:     #[link(name = "oldnames")]
// CHECK-NEXT:     unsafe extern "C" {}
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "C" {
// CHECK-NEXT:     fn abort();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: // { dg-options "/Zc:preprocessor" }
// CHECK-NEXT: fn check(got: i32, want: i32) {
// CHECK-NEXT:     if got != want {
// CHECK-NEXT:         unsafe { abort() };
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn asm_goto_to_end(mut value: i32) -> i32 {
// CHECK-NEXT:     let mut [[V_0:__v[0-9]+]]: u32 = 0;
// CHECK-NEXT:     let mut __slate_asm_target: bool = false;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "mov eax, [{0}]\ncmp eax, 10\njg {1}",
// CHECK-NEXT:             in(reg) core::ptr::addr_of!(value),
// CHECK-NEXT:             label {
// CHECK-NEXT:                 __slate_asm_target = true;
// CHECK-NEXT:             },
// CHECK-NEXT:             out("ax") [[V_0]],
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     if !__slate_asm_target {
// CHECK-NEXT:         return 5;
// CHECK-NEXT:     }
// CHECK-NEXT:     [[V_0]] as i32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn entry_label_to_end(mut value: i32) -> i32 {
// CHECK-NEXT:     let mut [[V_0]]: u32 = 0;
// CHECK-NEXT:     if value > 3 {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::asm!(
// CHECK-NEXT:                 "jmp 2f\nmov eax, 7\n2:\nmov eax, [{0}]",
// CHECK-NEXT:                 in(reg) core::ptr::addr_of!(value),
// CHECK-NEXT:                 out("ax") [[V_0]],
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:     } else {
// CHECK-NEXT:         return 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     [[V_0]] as i32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn entry_label_returns(mut value: i32) -> i32 {
// CHECK-NEXT:     if value > 3 {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::asm!(
// CHECK-NEXT:                 "jmp 2f\nmov dword ptr [{0}], 7\n2:\nadd dword ptr [{0}], 2",
// CHECK-NEXT:                 in(reg) core::ptr::addr_of_mut!(value),
// CHECK-NEXT:                 lateout("ax") _,
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:     } else {
// CHECK-NEXT:         return 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     value
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     check(asm_goto_to_end(4i32), 5i32);
// CHECK-NEXT:     check(asm_goto_to_end(40i32), 40i32);
// CHECK-NEXT:     check(entry_label_to_end(2i32), 1i32);
// CHECK-NEXT:     check(entry_label_to_end(9i32), 9i32);
// CHECK-NEXT:     check(entry_label_returns(2i32), 1i32);
// CHECK-NEXT:     check(entry_label_returns(9i32), 11i32);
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
