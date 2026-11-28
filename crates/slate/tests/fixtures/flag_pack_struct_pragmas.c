/* { dg-options "-fpack-struct=2" } */
int printf(const char *, ...);
struct ua { char c; int i __attribute__((aligned(8))); };
#pragma pack(4)
struct p4 { char c; double d; };
#pragma pack()
struct reset { char c; double d; };
#pragma pack(push, 8)
struct p8 { char c; double d; };
#pragma pack(pop)
struct popped { char c; double d; };
struct __attribute__((aligned(16))) al16 { char c; int i; };
union u { char c; double d; };
struct bf { char c; int x : 4; int y : 20; };
int main(void) {
  printf("%zu %zu %zu | %zu %zu | %zu %zu | %zu %zu | %zu %zu | %zu %zu | %zu %zu | %zu %zu\n",
    sizeof(struct ua), __builtin_offsetof(struct ua, i), _Alignof(struct ua),
    sizeof(struct p4), _Alignof(struct p4), sizeof(struct reset), _Alignof(struct reset),
    sizeof(struct p8), _Alignof(struct p8), sizeof(struct popped), _Alignof(struct popped),
    sizeof(struct al16), _Alignof(struct al16), sizeof(union u), _Alignof(union u),
    sizeof(struct bf), _Alignof(struct bf));
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu i686-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "C" {
// CHECK-NEXT:     fn printf([[ARG_0:arg[0-9]+]]: *const i8, ...) -> i32;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: // { dg-options "-fpack-struct=2" }
// CHECK-NEXT: #[repr(C, packed(2))]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct ua {
// CHECK-NEXT:     c: i8,
// CHECK-NEXT:     i: i32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// X86_64-UNKNOWN-LINUX-GNU-NEXT: #[repr(C, packed(4))]
// I686-UNKNOWN-LINUX-GNU-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct p4 {
// CHECK-NEXT:     c: i8,
// CHECK-NEXT:     d: f64,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, packed(2))]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct reset {
// CHECK-NEXT:     c: i8,
// CHECK-NEXT:     d: f64,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct p8 {
// CHECK-NEXT:     c: i8,
// CHECK-NEXT:     d: f64,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, packed(2))]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct popped {
// CHECK-NEXT:     c: i8,
// CHECK-NEXT:     d: f64,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct al16 {
// CHECK-NEXT:     c: core::mem::MaybeUninit<[u8; 1]>,
// CHECK-NEXT:     __slate_pad_1: [u8; 1],
// CHECK-NEXT:     i: core::mem::MaybeUninit<[u8; 4]>,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, packed(2))]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: union u {
// CHECK-NEXT:     c: i8,
// CHECK-NEXT:     d: f64,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(2))]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct bf {
// CHECK-NEXT:     c: i8,
// CHECK-NEXT:     __slate_bits_0: __slate_bits::__SlateBits7U0,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: mod __slate_bits {
// CHECK-NEXT:     #[derive(Clone, Copy)]
// CHECK-NEXT:     pub struct __SlateBits7U0 {
// CHECK-NEXT:         pub bytes: [u8; 3],
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl __slate_bits::__SlateBits7U0 {
// CHECK-NEXT:     const fn __get_x(&self) -> i32 {
// CHECK-NEXT:         bitint::load_bits_signed(&self.bytes, 0, 4) as i32
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __set_x(&mut self, value: i32) {
// CHECK-NEXT:         bitint::store_bits(&mut self.bytes, 0, 4, value as u128)
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __get_y(&self) -> i32 {
// CHECK-NEXT:         bitint::load_bits_signed(&self.bytes, 4, 20) as i32
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __set_y(&mut self, value: i32) {
// CHECK-NEXT:         bitint::store_bits(&mut self.bytes, 4, 20, value as u128)
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         printf(
// CHECK-NEXT:             c"%zu %zu %zu | %zu %zu | %zu %zu | %zu %zu | %zu %zu | %zu %zu | %zu %zu | %zu %zu\n"
// CHECK-NEXT:                 .as_ptr(),
// X86_64-UNKNOWN-LINUX-GNU-NEXT:             core::mem::size_of::<ua>() as u64,
// X86_64-UNKNOWN-LINUX-GNU-NEXT:             core::mem::offset_of!(ua, i) as u64,
// X86_64-UNKNOWN-LINUX-GNU-NEXT:             core::mem::align_of::<ua>() as u64,
// X86_64-UNKNOWN-LINUX-GNU-NEXT:             core::mem::size_of::<p4>() as u64,
// X86_64-UNKNOWN-LINUX-GNU-NEXT:             core::mem::align_of::<p4>() as u64,
// X86_64-UNKNOWN-LINUX-GNU-NEXT:             core::mem::size_of::<reset>() as u64,
// X86_64-UNKNOWN-LINUX-GNU-NEXT:             core::mem::align_of::<reset>() as u64,
// X86_64-UNKNOWN-LINUX-GNU-NEXT:             core::mem::size_of::<p8>() as u64,
// X86_64-UNKNOWN-LINUX-GNU-NEXT:             core::mem::align_of::<p8>() as u64,
// X86_64-UNKNOWN-LINUX-GNU-NEXT:             core::mem::size_of::<popped>() as u64,
// X86_64-UNKNOWN-LINUX-GNU-NEXT:             core::mem::align_of::<popped>() as u64,
// X86_64-UNKNOWN-LINUX-GNU-NEXT:             core::mem::size_of::<al16>() as u64,
// X86_64-UNKNOWN-LINUX-GNU-NEXT:             core::mem::align_of::<al16>() as u64,
// X86_64-UNKNOWN-LINUX-GNU-NEXT:             core::mem::size_of::<u>() as u64,
// X86_64-UNKNOWN-LINUX-GNU-NEXT:             core::mem::align_of::<u>() as u64,
// X86_64-UNKNOWN-LINUX-GNU-NEXT:             core::mem::size_of::<bf>() as u64,
// X86_64-UNKNOWN-LINUX-GNU-NEXT:             core::mem::align_of::<bf>() as u64,
// I686-UNKNOWN-LINUX-GNU-NEXT:             core::mem::size_of::<ua>() as u32,
// I686-UNKNOWN-LINUX-GNU-NEXT:             core::mem::offset_of!(ua, i) as u32,
// I686-UNKNOWN-LINUX-GNU-NEXT:             core::mem::align_of::<ua>() as u32,
// I686-UNKNOWN-LINUX-GNU-NEXT:             core::mem::size_of::<p4>() as u32,
// I686-UNKNOWN-LINUX-GNU-NEXT:             core::mem::align_of::<p4>() as u32,
// I686-UNKNOWN-LINUX-GNU-NEXT:             core::mem::size_of::<reset>() as u32,
// I686-UNKNOWN-LINUX-GNU-NEXT:             core::mem::align_of::<reset>() as u32,
// I686-UNKNOWN-LINUX-GNU-NEXT:             core::mem::size_of::<p8>() as u32,
// I686-UNKNOWN-LINUX-GNU-NEXT:             core::mem::align_of::<p8>() as u32,
// I686-UNKNOWN-LINUX-GNU-NEXT:             core::mem::size_of::<popped>() as u32,
// I686-UNKNOWN-LINUX-GNU-NEXT:             core::mem::align_of::<popped>() as u32,
// I686-UNKNOWN-LINUX-GNU-NEXT:             core::mem::size_of::<al16>() as u32,
// I686-UNKNOWN-LINUX-GNU-NEXT:             core::mem::align_of::<al16>() as u32,
// I686-UNKNOWN-LINUX-GNU-NEXT:             core::mem::size_of::<u>() as u32,
// I686-UNKNOWN-LINUX-GNU-NEXT:             core::mem::align_of::<u>() as u32,
// I686-UNKNOWN-LINUX-GNU-NEXT:             core::mem::size_of::<bf>() as u32,
// I686-UNKNOWN-LINUX-GNU-NEXT:             core::mem::align_of::<bf>() as u32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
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
