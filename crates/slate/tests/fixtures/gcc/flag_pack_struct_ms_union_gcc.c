/* { dg-options "-fpack-struct=1" } */
#include <stdio.h>
#include <string.h>

typedef union __attribute__((ms_struct)) {
    int a : 15;
    unsigned b : 7;
    unsigned char c : 7;
} two_bytes;

typedef union __attribute__((ms_struct)) {
    unsigned long long a : 35;
    unsigned b : 20;
} five_bytes;

typedef union __attribute__((ms_struct)) {
    unsigned long long a : 9;
    unsigned char bytes[3];
} mixed;

typedef struct {
    char lead;
    two_bytes value;
    char tail;
} holder;

static void dump(const char *name, const void *value, size_t size) {
    const unsigned char *bytes = value;
    printf("%s", name);
    for (size_t i = 0; i < size; i++) printf(" %02x", bytes[i]);
    printf("\n");
}

int main(void) {
    two_bytes two[3];
    five_bytes five[2];
    mixed mix[2];
    holder held;
    memset(two, 0, sizeof two);
    memset(five, 0, sizeof five);
    memset(mix, 0, sizeof mix);
    memset(&held, 0xff, sizeof held);
    printf("%d %d %d %d\n", (int)sizeof(two_bytes), (int)sizeof(five_bytes), (int)sizeof(mixed), (int)sizeof(holder));
    two[0].a = -3;
    two[1].b = 100;
    two[2].c = 77;
    five[0].a = 0x5abcdef12ULL;
    five[1].b = 0xfffff;
    mix[0].a = 0x1ff;
    mix[1].bytes[2] = 9;
    mix[1].a = 0x155;
    held.value.a = 1;
    dump("two", two, sizeof two);
    dump("five", five, sizeof five);
    dump("mix", mix, sizeof mix);
    dump("held", &held, sizeof held);
    printf("%d %d %d %llx %x %x\n", two[0].a, two[1].b, two[2].c, (unsigned long long)five[0].a, five[1].b, (int)mix[1].a);
    return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: //! { dg-options "-fpack-struct=1" }
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: union __SlateRecord_flag_pack_struct_ms_union_gcc_c_5 {
// CHECK-NEXT:     __slate_bits_0: __slate_bits::__SlateBits1U0,
// CHECK-NEXT:     __slate_bits_1: __slate_bits::__SlateBits1U1,
// CHECK-NEXT:     __slate_bits_2: __slate_bits::__SlateBits1U2,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: union __SlateRecord_flag_pack_struct_ms_union_gcc_c_11 {
// CHECK-NEXT:     __slate_bits_0: __slate_bits::__SlateBits3U0,
// CHECK-NEXT:     __slate_bits_1: __slate_bits::__SlateBits3U1,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: union __SlateRecord_flag_pack_struct_ms_union_gcc_c_16 {
// CHECK-NEXT:     __slate_bits_0: __slate_bits::__SlateBits5U0,
// CHECK-NEXT:     bytes: [u8; 3],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl __SlateRecord_flag_pack_struct_ms_union_gcc_c_16 {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         bytes: [0u8; 3],
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_flag_pack_struct_ms_union_gcc_c_21 {
// CHECK-NEXT:     lead: i8,
// CHECK-NEXT:     value: __SlateRecord_flag_pack_struct_ms_union_gcc_c_5,
// CHECK-NEXT:     tail: i8,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: mod __slate_bits {
// CHECK-NEXT:     #[derive(Clone, Copy)]
// CHECK-NEXT:     pub struct __SlateBits1U0 {
// CHECK-NEXT:         pub bytes: [u8; 2],
// CHECK-NEXT:     }
// CHECK-NEXT:     #[derive(Clone, Copy)]
// CHECK-NEXT:     pub struct __SlateBits1U1 {
// CHECK-NEXT:         pub bytes: [u8; 2],
// CHECK-NEXT:     }
// CHECK-NEXT:     #[bitfields::bitfield(u8, c_names = true, new = false, from_into_bits = false, from_traits = false, default = false, debug = false, builder = false, bit_ops = false)]
// CHECK-NEXT:     pub struct __SlateBits1U2 {
// CHECK-NEXT:         #[bits(7)]
// CHECK-NEXT:         pub c: u8,
// CHECK-NEXT:         #[bits(1, access = na)]
// CHECK-NEXT:         pub __slate_pad_1: u8,
// CHECK-NEXT:     }
// CHECK-NEXT:     #[derive(Clone, Copy)]
// CHECK-NEXT:     pub struct __SlateBits3U0 {
// CHECK-NEXT:         pub bytes: [u8; 5],
// CHECK-NEXT:     }
// CHECK-NEXT:     #[derive(Clone, Copy)]
// CHECK-NEXT:     pub struct __SlateBits3U1 {
// CHECK-NEXT:         pub bytes: [u8; 4],
// CHECK-NEXT:     }
// CHECK-NEXT:     #[derive(Clone, Copy)]
// CHECK-NEXT:     pub struct __SlateBits5U0 {
// CHECK-NEXT:         pub bytes: [u8; 3],
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl __slate_bits::__SlateBits1U0 {
// CHECK-NEXT:     const fn __get_a(&self) -> i32 {
// CHECK-NEXT:         bitint::load_bits_signed(&self.bytes, 0, 15) as i32
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __set_a(&mut self, value: i32) {
// CHECK-NEXT:         bitint::store_bits(&mut self.bytes, 0, 15, value as u128)
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl __slate_bits::__SlateBits1U1 {
// CHECK-NEXT:     const fn __get_b(&self) -> u32 {
// CHECK-NEXT:         bitint::load_bits(&self.bytes, 0, 7) as u32
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __set_b(&mut self, value: u32) {
// CHECK-NEXT:         bitint::store_bits(&mut self.bytes, 0, 7, value as u128)
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl __slate_bits::__SlateBits3U0 {
// CHECK-NEXT:     const fn __get_a(&self) -> u64 {
// CHECK-NEXT:         bitint::load_bits(&self.bytes, 0, 35) as u64
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __set_a(&mut self, value: u64) {
// CHECK-NEXT:         bitint::store_bits(&mut self.bytes, 0, 35, value as u128)
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl __slate_bits::__SlateBits3U1 {
// CHECK-NEXT:     const fn __get_b(&self) -> u32 {
// CHECK-NEXT:         bitint::load_bits(&self.bytes, 0, 20) as u32
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __set_b(&mut self, value: u32) {
// CHECK-NEXT:         bitint::store_bits(&mut self.bytes, 0, 20, value as u128)
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl __slate_bits::__SlateBits5U0 {
// CHECK-NEXT:     const fn __get_a(&self) -> u64 {
// CHECK-NEXT:         bitint::load_bits(&self.bytes, 0, 9) as u64
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __set_a(&mut self, value: u64) {
// CHECK-NEXT:         bitint::store_bits(&mut self.bytes, 0, 9, value as u128)
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn dump(name: *const i8, value: *const (), size: u64) {
// CHECK-NEXT:     let bytes: *const u8 = value as *const u8;
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%s".as_ptr(), name) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     for i in 0..size {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(c" %02x".as_ptr(), *bytes.add(i as usize) as i32)
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("");
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut two: [__SlateRecord_flag_pack_struct_ms_union_gcc_c_5; 3] = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut five: [__SlateRecord_flag_pack_struct_ms_union_gcc_c_11; 2] = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut mix: [__SlateRecord_flag_pack_struct_ms_union_gcc_c_16; 2] = [__SlateRecord_flag_pack_struct_ms_union_gcc_c_16::ZERO; 2];
// CHECK-NEXT:     let mut held: __SlateRecord_flag_pack_struct_ms_union_gcc_c_21 = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_bytes(
// CHECK-NEXT:             two.as_mut_ptr() as *mut u8,
// CHECK-NEXT:             0u8,
// CHECK-NEXT:             (core::mem::size_of::<[__SlateRecord_flag_pack_struct_ms_union_gcc_c_5; 3]>()
// CHECK-NEXT:                 as u64) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_bytes(
// CHECK-NEXT:             five.as_mut_ptr() as *mut u8,
// CHECK-NEXT:             0u8,
// CHECK-NEXT:             (core::mem::size_of::<[__SlateRecord_flag_pack_struct_ms_union_gcc_c_11; 2]>()
// CHECK-NEXT:                 as u64) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_bytes(
// CHECK-NEXT:             mix.as_mut_ptr() as *mut u8,
// CHECK-NEXT:             0u8,
// CHECK-NEXT:             (core::mem::size_of::<[__SlateRecord_flag_pack_struct_ms_union_gcc_c_16; 2]>()
// CHECK-NEXT:                 as u64) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_bytes(
// CHECK-NEXT:             core::ptr::addr_of_mut!(held) as *mut u8,
// CHECK-NEXT:             0xffu8,
// CHECK-NEXT:             (core::mem::size_of::<__SlateRecord_flag_pack_struct_ms_union_gcc_c_21>()
// CHECK-NEXT:                 as u64) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {} {} {}",
// CHECK-NEXT:         core::mem::size_of::<__SlateRecord_flag_pack_struct_ms_union_gcc_c_5>() as i32,
// CHECK-NEXT:         core::mem::size_of::<__SlateRecord_flag_pack_struct_ms_union_gcc_c_11>() as i32,
// CHECK-NEXT:         core::mem::size_of::<__SlateRecord_flag_pack_struct_ms_union_gcc_c_16>() as i32,
// CHECK-NEXT:         core::mem::size_of::<__SlateRecord_flag_pack_struct_ms_union_gcc_c_21>() as i32
// CHECK-NEXT:     );
// CHECK-NEXT:     unsafe { two[0].__slate_bits_0.__set_a(-3i32) };
// CHECK-NEXT:     unsafe { two[1].__slate_bits_1.__set_b(100u32) };
// CHECK-NEXT:     unsafe { two[2].__slate_bits_2.__set_c(77u8) };
// CHECK-NEXT:     unsafe { five[0].__slate_bits_0.__set_a(0x5abcdef12u64) };
// CHECK-NEXT:     unsafe { five[1].__slate_bits_1.__set_b(0xfffffu32) };
// CHECK-NEXT:     unsafe { mix[0].__slate_bits_0.__set_a(0x1ffu64) };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         mix[1].bytes[2] = 9;
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe { mix[1].__slate_bits_0.__set_a(0x155u64) };
// CHECK-NEXT:     unsafe { held.value.__slate_bits_0.__set_a(1i32) };
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"two".as_ptr(),
// CHECK-NEXT:         two.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[__SlateRecord_flag_pack_struct_ms_union_gcc_c_5; 3]>()
// CHECK-NEXT:             as u64,
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"five".as_ptr(),
// CHECK-NEXT:         five.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[__SlateRecord_flag_pack_struct_ms_union_gcc_c_11; 2]>()
// CHECK-NEXT:             as u64,
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"mix".as_ptr(),
// CHECK-NEXT:         mix.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[__SlateRecord_flag_pack_struct_ms_union_gcc_c_16; 2]>()
// CHECK-NEXT:             as u64,
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"held".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(held) as *const (),
// CHECK-NEXT:         core::mem::size_of::<__SlateRecord_flag_pack_struct_ms_union_gcc_c_21>() as u64,
// CHECK-NEXT:     );
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%d %d %d %llx %x %x\n".as_ptr(),
// CHECK-NEXT:             two[0].__slate_bits_0.__get_a(),
// CHECK-NEXT:             two[1].__slate_bits_1.__get_b() as i32,
// CHECK-NEXT:             two[2].__slate_bits_2.__get_c() as i32,
// CHECK-NEXT:             five[0].__slate_bits_0.__get_a(),
// CHECK-NEXT:             five[1].__slate_bits_1.__get_b() as i32,
// CHECK-NEXT:             mix[1].__slate_bits_0.__get_a() as i32,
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
