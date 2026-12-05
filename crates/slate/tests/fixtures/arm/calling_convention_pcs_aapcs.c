#include <stdio.h>

__asm__(".text\n"
        ".globl soft_identity\n"
        ".type soft_identity, %function\n"
        "soft_identity:\n"
        "    vmov.f32 s0, #2.0\n"
        "    bx lr\n"
        ".globl soft_call\n"
        ".type soft_call, %function\n"
        "soft_call:\n"
        "    push {r4, lr}\n"
        "    mov r4, r0\n"
        "    movw r0, #0\n"
        "    movt r0, #0x4040\n"
        "    vmov.f32 s0, #1.0\n"
        "    blx r4\n"
        "    pop {r4, pc}\n");

typedef __attribute__((pcs("aapcs"))) float soft_fn(float);

__attribute__((pcs("aapcs"))) float soft_identity(float value);
__attribute__((pcs("aapcs"))) float soft_call(soft_fn *callback);

static __attribute__((pcs("aapcs"))) float twice(float value) {
    return value * 2.0f;
}

static __attribute__((pcs("aapcs-vfp"))) float vfp_add(float a, float b) {
    return a + b;
}

int main(void) {
    printf("%g\n", soft_identity(5.0f));
    printf("%g\n", soft_call(twice));
    float (__attribute__((pcs("aapcs-vfp"))) *add)(float, float) = vfp_add;
    printf("%g\n", add(1.5f, 2.0f));
    return 0;
}

// SLATE-FILECHECK-BEGIN armv7-unknown-linux-gnueabihf
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "aapcs" {
// CHECK-NEXT:     fn soft_identity([[ARG_0:arg[0-9]+]]: f32) -> f32;
// CHECK-NEXT:     fn soft_call([[ARG_0]]: Option<unsafe extern "aapcs-unwind" fn(f32) -> f32>) -> f32;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: core::arch::global_asm!(
// CHECK-NEXT:     ".text\n.globl soft_identity\n.type soft_identity, %function\nsoft_identity:\n    vmov.f32 s0, #2.0\n    bx lr\n.globl soft_call\n.type soft_call, %function\nsoft_call:\n    push {{[{][{]}}r4, lr}}\n    mov r4, r0\n    movw r0, #0\n    movt r0, #0x4040\n    vmov.f32 s0, #1.0\n    blx r4\n    pop {{[{][{]}}r4, pc}}\n",
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: extern "aapcs-unwind" fn twice(value: f32) -> f32 {
// CHECK-NEXT:     value * 2.0f32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: extern "C-unwind" fn vfp_add(a: f32, b: f32) -> f32 {
// CHECK-NEXT:     a + b
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%g\n".as_ptr(), soft_identity(5.0f32) as f64) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%g\n".as_ptr(), soft_call(Some(twice)) as f64) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let add: Option<unsafe extern "C-unwind" fn(f32, f32) -> f32> = Some(vfp_add);
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"%g\n".as_ptr(), add.unwrap()(1.5f32, 2.0f32) as f64)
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
