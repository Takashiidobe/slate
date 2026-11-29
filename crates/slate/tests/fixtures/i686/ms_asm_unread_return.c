/* { dg-options "-fms-extensions" } */
#include <stdio.h>

static int both_arms(int v) {
  int r;
  __asm {
    mov eax, v
    mov r, eax
  }
  if (v > 3)
    return r + 1;
  else
    return r - 1;
}

static unsigned long long wide(int v) {
  int r;
  __asm {
    mov eax, v
    mov edx, 1
    add eax, edx
    mov r, eax
  }
  return (unsigned long long)r << 33;
}

static int no_register_written(int v) {
  __asm add v, 4
  return v;
}

static int endless(int v) {
  for (;;) {
    __asm add v, 1
    if (v > 10)
      return v;
  }
}

static int every_case(int v) {
  __asm add v, 1
  switch (v) {
  case 1:
    return 10;
  default:
    return 20;
  }
}

static int goto_return(int v) {
  __asm add v, 1
  if (v > 5)
    goto out;
  return v;
out:
  return -v;
}

static int irreducible(int v) {
  int n = 0;
  if (v > 2)
    goto middle;
top:
  __asm add n, 1
middle:
  n += 10;
  if (n < 40)
    goto top;
  return n;
}

static int break_to_end(int v) {
  for (;;) {
    __asm mov eax, v
    if (v > 0)
      break;
    v++;
  }
}

static int nested_break(int v) {
  for (;;) {
    __asm mov eax, v
    switch (v) {
    case 3:
      return 30;
    default:
      v++;
      break;
    }
    if (v > 5)
      return v;
  }
}

static int goto_end(int v) {
  __asm mov eax, v
  if (v > 1)
    goto end;
  return 5;
end:;
}

static int missing_default(int v) {
  __asm mov eax, v
  switch (v) {
  case 1:
    return 10;
  }
}

static int switch_break(int v) {
  __asm mov eax, v
  switch (v) {
  case 1:
    break;
  default:
    return 20;
  }
}

static int one_arm(int v) {
  __asm mov eax, v
  if (v > 3)
    return 1;
}

static int while_end(int v) {
  __asm mov eax, v
  while (v > 3)
    return 2;
}

int main(void) {
  printf("%d %d %llx %d\n", both_arms(2), both_arms(6), wide(3),
         no_register_written(5));
  printf("%d %d %d %d %d\n", endless(2), every_case(0), every_case(1),
         goto_return(1), goto_return(9));
  printf("%d %d\n", irreducible(1), irreducible(3));
  printf("%d %d %d\n", break_to_end(-2), nested_break(1), nested_break(4));
  printf("%d %d %d %d\n", goto_end(1), goto_end(7), missing_default(1),
         missing_default(8));
  printf("%d %d\n", switch_break(1), switch_break(2));
  printf("%d %d %d %d\n", one_arm(2), one_arm(4), while_end(3), while_end(5));
  return 0;
}

// SLATE-FILECHECK-BEGIN i686-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: //! { dg-options "-fms-extensions" }
// CHECK-NEXT: fn both_arms(mut v: i32) -> i32 {
// CHECK-NEXT:     let mut r: i32 = 0;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "mov eax, [{0}]\nmov [{1}], eax",
// CHECK-NEXT:             in(reg) core::ptr::addr_of!(v),
// CHECK-NEXT:             in(reg) core::ptr::addr_of_mut!(r),
// CHECK-NEXT:             out("ax") _,
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     if v > 3 {
// CHECK-NEXT:         return r + 1;
// CHECK-NEXT:     } else {
// CHECK-NEXT:         return r - 1;
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn wide(mut v: i32) -> u64 {
// CHECK-NEXT:     let mut r: i32 = 0;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "mov eax, [{0}]\nmov edx, 1\nadd eax, edx\nmov [{1}], eax",
// CHECK-NEXT:             in(reg) core::ptr::addr_of!(v),
// CHECK-NEXT:             in(reg) core::ptr::addr_of_mut!(r),
// CHECK-NEXT:             out("ax") _,
// CHECK-NEXT:             out("dx") _,
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     (r as u64) << 33i32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn no_register_written(mut v: i32) -> i32 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "add dword ptr [{0}], 4",
// CHECK-NEXT:             in(reg) core::ptr::addr_of_mut!(v),
// CHECK-NEXT:             lateout("ax") _,
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     v
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn endless(mut v: i32) -> i32 {
// CHECK-NEXT:     loop {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::asm!(
// CHECK-NEXT:                 "add dword ptr [{0}], 1",
// CHECK-NEXT:                 in(reg) core::ptr::addr_of_mut!(v),
// CHECK-NEXT:                 lateout("ax") _,
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:         if v > 10 {
// CHECK-NEXT:             return v;
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn every_case(mut v: i32) -> i32 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "add dword ptr [{0}], 1",
// CHECK-NEXT:             in(reg) core::ptr::addr_of_mut!(v),
// CHECK-NEXT:             lateout("ax") _,
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     match v {
// CHECK-NEXT:         1 => {
// CHECK-NEXT:             return 10;
// CHECK-NEXT:         }
// CHECK-NEXT:         _ => {
// CHECK-NEXT:             return 20;
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe { core::mem::zeroed() }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn goto_return(mut v: i32) -> i32 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "add dword ptr [{0}], 1",
// CHECK-NEXT:             in(reg) core::ptr::addr_of_mut!(v),
// CHECK-NEXT:             lateout("ax") _,
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     if v <= 5 {
// CHECK-NEXT:         return v;
// CHECK-NEXT:     }
// CHECK-NEXT:     -v
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn irreducible(v: i32) -> i32 {
// CHECK-NEXT:     let mut n: i32 = 0;
// CHECK-NEXT:     let mut __slate_state: usize = 3usize;
// CHECK-NEXT:     if v > 2 {
// CHECK-NEXT:         __slate_state = 1;
// CHECK-NEXT:     } else {
// CHECK-NEXT:         __slate_state = 2;
// CHECK-NEXT:     }
// CHECK-NEXT:     loop {
// CHECK-NEXT:         match __slate_state {
// CHECK-NEXT:             1 => {
// CHECK-NEXT:                 n += 10;
// CHECK-NEXT:                 if n < 40 {
// CHECK-NEXT:                     __slate_state = 2;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     break;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             _ => {
// CHECK-NEXT:                 unsafe {
// CHECK-NEXT:                     core::arch::asm!(
// CHECK-NEXT:                         "add dword ptr [{0}], 1",
// CHECK-NEXT:                         in(reg) core::ptr::addr_of_mut!(n),
// CHECK-NEXT:                         lateout("ax") _,
// CHECK-NEXT:                     );
// CHECK-NEXT:                 }
// CHECK-NEXT:                 __slate_state = 1;
// CHECK-NEXT:             }
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT:     n
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn break_to_end(mut v: i32) -> i32 {
// CHECK-NEXT:     let mut [[V_0:__v[0-9]+]]: u32 = 0;
// CHECK-NEXT:     loop {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::asm!(
// CHECK-NEXT:                 "mov eax, [{0}]",
// CHECK-NEXT:                 in(reg) core::ptr::addr_of!(v),
// CHECK-NEXT:                 out("ax") [[V_0]],
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:         if v > 0 {
// CHECK-NEXT:             break;
// CHECK-NEXT:         }
// CHECK-NEXT:         v += 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     [[V_0]] as i32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn nested_break(mut v: i32) -> i32 {
// CHECK-NEXT:     loop {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::asm!(
// CHECK-NEXT:                 "mov eax, [{0}]",
// CHECK-NEXT:                 in(reg) core::ptr::addr_of!(v),
// CHECK-NEXT:                 out("ax") _,
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:         match v {
// CHECK-NEXT:             3 => {
// CHECK-NEXT:                 return 30;
// CHECK-NEXT:             }
// CHECK-NEXT:             _ => {
// CHECK-NEXT:                 v += 1;
// CHECK-NEXT:             }
// CHECK-NEXT:         }
// CHECK-NEXT:         if v > 5 {
// CHECK-NEXT:             return v;
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn goto_end(mut v: i32) -> i32 {
// CHECK-NEXT:     let mut [[V_0]]: u32 = 0;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "mov eax, [{0}]",
// CHECK-NEXT:             in(reg) core::ptr::addr_of!(v),
// CHECK-NEXT:             out("ax") [[V_0]],
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     if v <= 1 {
// CHECK-NEXT:         return 5;
// CHECK-NEXT:     }
// CHECK-NEXT:     [[V_0]] as i32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn missing_default(mut v: i32) -> i32 {
// CHECK-NEXT:     let mut [[V_0]]: u32 = 0;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "mov eax, [{0}]",
// CHECK-NEXT:             in(reg) core::ptr::addr_of!(v),
// CHECK-NEXT:             out("ax") [[V_0]],
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     match v {
// CHECK-NEXT:         1 => {
// CHECK-NEXT:             return 10;
// CHECK-NEXT:         }
// CHECK-NEXT:         _ => {}
// CHECK-NEXT:     }
// CHECK-NEXT:     [[V_0]] as i32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn switch_break(mut v: i32) -> i32 {
// CHECK-NEXT:     let mut [[V_0]]: u32 = 0;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "mov eax, [{0}]",
// CHECK-NEXT:             in(reg) core::ptr::addr_of!(v),
// CHECK-NEXT:             out("ax") [[V_0]],
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     match v {
// CHECK-NEXT:         1 => {}
// CHECK-NEXT:         _ => {
// CHECK-NEXT:             return 20;
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT:     [[V_0]] as i32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn one_arm(mut v: i32) -> i32 {
// CHECK-NEXT:     let mut [[V_0]]: u32 = 0;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "mov eax, [{0}]",
// CHECK-NEXT:             in(reg) core::ptr::addr_of!(v),
// CHECK-NEXT:             out("ax") [[V_0]],
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     if v > 3 {
// CHECK-NEXT:         return 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     [[V_0]] as i32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn while_end(mut v: i32) -> i32 {
// CHECK-NEXT:     let mut [[V_0]]: u32 = 0;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "mov eax, [{0}]",
// CHECK-NEXT:             in(reg) core::ptr::addr_of!(v),
// CHECK-NEXT:             out("ax") [[V_0]],
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     while v > 3 {
// CHECK-NEXT:         return 2;
// CHECK-NEXT:     }
// CHECK-NEXT:     [[V_0]] as i32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%d %d %llx %d\n".as_ptr(),
// CHECK-NEXT:             both_arms(2i32),
// CHECK-NEXT:             both_arms(6i32),
// CHECK-NEXT:             wide(3i32),
// CHECK-NEXT:             no_register_written(5i32),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {} {} {} {}",
// CHECK-NEXT:         endless(2i32),
// CHECK-NEXT:         every_case(0i32),
// CHECK-NEXT:         every_case(1i32),
// CHECK-NEXT:         goto_return(1i32),
// CHECK-NEXT:         goto_return(9i32)
// CHECK-NEXT:     );
// CHECK-NEXT:     println!("{} {}", irreducible(1i32), irreducible(3i32));
// CHECK-NEXT:     println!("{} {} {}", break_to_end(-2i32), nested_break(1i32), nested_break(4i32));
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {} {} {}",
// CHECK-NEXT:         goto_end(1i32),
// CHECK-NEXT:         goto_end(7i32),
// CHECK-NEXT:         missing_default(1i32),
// CHECK-NEXT:         missing_default(8i32)
// CHECK-NEXT:     );
// CHECK-NEXT:     println!("{} {}", switch_break(1i32), switch_break(2i32));
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {} {} {}",
// CHECK-NEXT:         one_arm(2i32),
// CHECK-NEXT:         one_arm(4i32),
// CHECK-NEXT:         while_end(3i32),
// CHECK-NEXT:         while_end(5i32)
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
