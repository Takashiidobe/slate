#![no_std]
#![feature(core_intrinsics, f16, portable_simd)]
#![cfg_attr(
    target_arch = "arm",
    feature(arm_target_feature, stdarch_arm_neon_intrinsics)
)]
#![allow(non_camel_case_types, non_upper_case_globals, internal_features)]

mod strings;
pub use strings::*;

mod bfloat16;
pub use bfloat16::bf16;

#[cfg(feature = "std")]
extern crate std;

#[cfg(feature = "std")]
mod hosted;
#[cfg(feature = "std")]
pub use hosted::*;

#[cfg(feature = "std")]
mod print;
#[cfg(feature = "std")]
pub use print::*;

#[cfg(feature = "std")]
mod process;
#[cfg(feature = "std")]
pub use process::*;

#[cfg(feature = "std")]
mod vec;
#[cfg(feature = "std")]
pub use vec::VecExt;

#[cfg(target_vendor = "apple")]
pub use mach2 as mach;

#[cfg(any(target_arch = "x86", target_arch = "x86_64"))]
mod x86_builtins;
#[cfg(any(target_arch = "x86", target_arch = "x86_64"))]
pub use x86_builtins::*;

#[cfg(target_arch = "x86_64")]
mod sysv_memory;
#[cfg(target_arch = "x86_64")]
pub use sysv_memory::*;

#[cfg(all(windows, any(target_arch = "x86", target_arch = "x86_64")))]
mod string_intrinsics {
    #[inline]
    unsafe fn movs<T: Copy>(dst: *mut T, src: *const T, n: usize) {
        if (dst as usize).wrapping_sub(src as usize) >= n * size_of::<T>() {
            unsafe { core::ptr::copy(src, dst, n) };
        } else {
            for i in 0..n {
                unsafe { dst.add(i).write(src.add(i).read()) };
            }
        }
    }

    #[inline]
    unsafe fn stos<T: Copy>(dst: *mut T, value: T, n: usize) {
        for i in 0..n {
            unsafe { dst.add(i).write(value) };
        }
    }

    #[inline]
    pub unsafe fn __movsb(dst: *mut u8, src: *const u8, n: usize) {
        unsafe { movs(dst, src, n) }
    }

    #[inline]
    pub unsafe fn __movsw(dst: *mut u16, src: *const u16, n: usize) {
        unsafe { movs(dst, src, n) }
    }

    #[inline]
    pub unsafe fn __movsd(dst: *mut u32, src: *const u32, n: usize) {
        unsafe { movs(dst, src, n) }
    }

    #[cfg(target_arch = "x86_64")]
    #[inline]
    pub unsafe fn __movsq(dst: *mut u64, src: *const u64, n: usize) {
        unsafe { movs(dst, src, n) }
    }

    #[inline]
    pub unsafe fn __stosb(dst: *mut u8, value: u8, n: usize) {
        unsafe { core::ptr::write_bytes(dst, value, n) }
    }

    #[inline]
    pub unsafe fn __stosw(dst: *mut u16, value: u16, n: usize) {
        unsafe { stos(dst, value, n) }
    }

    #[inline]
    pub unsafe fn __stosd(dst: *mut u32, value: u32, n: usize) {
        unsafe { stos(dst, value, n) }
    }

    #[cfg(target_arch = "x86_64")]
    #[inline]
    pub unsafe fn __stosq(dst: *mut u64, value: u64, n: usize) {
        unsafe { stos(dst, value, n) }
    }
}

#[cfg(all(windows, any(target_arch = "x86", target_arch = "x86_64")))]
pub use string_intrinsics::*;

#[cfg(any(target_arch = "aarch64", target_arch = "arm"))]
mod neon;
#[cfg(any(target_arch = "aarch64", target_arch = "arm"))]
pub use neon::*;

#[cfg(any(target_arch = "x86", target_arch = "x86_64"))]
mod mmx;
#[cfg(any(target_arch = "x86", target_arch = "x86_64"))]
pub use mmx::*;

#[cfg(all(windows, any(target_arch = "x86_64", target_arch = "aarch64")))]
#[inline]
pub fn __mulh(a: i64, b: i64) -> i64 {
    ((a as i128 * b as i128) >> 64) as i64
}

#[cfg(all(windows, any(target_arch = "x86_64", target_arch = "aarch64")))]
#[inline]
pub fn __umulh(a: u64, b: u64) -> u64 {
    ((a as u128 * b as u128) >> 64) as u64
}

#[cfg(all(windows, any(target_arch = "x86", target_arch = "x86_64")))]
mod machine_intrinsics {
    #[cfg(target_arch = "x86")]
    use core::arch::x86 as arch;
    #[cfg(target_arch = "x86_64")]
    use core::arch::x86_64 as arch;

    #[inline]
    pub unsafe fn __cpuidex(regs: *mut i32, leaf: i32, subleaf: i32) {
        let result = arch::__cpuid_count(leaf as u32, subleaf as u32);
        let values = [result.eax, result.ebx, result.ecx, result.edx];
        for (index, value) in values.into_iter().enumerate() {
            unsafe { regs.add(index).write(value as i32) };
        }
    }

    #[inline]
    pub unsafe fn __cpuid(regs: *mut i32, leaf: i32) {
        unsafe { __cpuidex(regs, leaf, 0) }
    }

    #[inline]
    pub unsafe fn _addcarry_u32(carry: u8, a: u32, b: u32, out: *mut u32) -> u8 {
        let sum = a as u64 + b as u64 + (carry != 0) as u64;
        unsafe { out.write(sum as u32) };
        (sum >> 32) as u8
    }

    #[inline]
    pub unsafe fn _subborrow_u32(borrow: u8, a: u32, b: u32, out: *mut u32) -> u8 {
        let diff = a as i64 - b as i64 - (borrow != 0) as i64;
        unsafe { out.write(diff as u32) };
        (diff < 0) as u8
    }

    #[cfg(target_arch = "x86_64")]
    #[inline]
    pub unsafe fn _addcarry_u64(carry: u8, a: u64, b: u64, out: *mut u64) -> u8 {
        let sum = a as u128 + b as u128 + (carry != 0) as u128;
        unsafe { out.write(sum as u64) };
        (sum >> 64) as u8
    }

    #[cfg(target_arch = "x86_64")]
    #[inline]
    pub unsafe fn _subborrow_u64(borrow: u8, a: u64, b: u64, out: *mut u64) -> u8 {
        let diff = a as i128 - b as i128 - (borrow != 0) as i128;
        unsafe { out.write(diff as u64) };
        (diff < 0) as u8
    }

    #[cfg(target_arch = "x86_64")]
    #[inline]
    pub unsafe fn _mul128(a: i64, b: i64, high: *mut i64) -> i64 {
        let product = a as i128 * b as i128;
        unsafe { high.write((product >> 64) as i64) };
        product as i64
    }

    #[cfg(target_arch = "x86_64")]
    #[inline]
    pub unsafe fn _umul128(a: u64, b: u64, high: *mut u64) -> u64 {
        let product = a as u128 * b as u128;
        unsafe { high.write((product >> 64) as u64) };
        product as u64
    }
}

#[cfg(all(windows, any(target_arch = "x86", target_arch = "x86_64")))]
pub use machine_intrinsics::*;

#[cfg(target_pointer_width = "64")]
pub type size_t = u64;
#[cfg(target_pointer_width = "32")]
pub type size_t = u32;

#[cfg(target_pointer_width = "64")]
pub type uintptr_t = u64;
#[cfg(target_pointer_width = "32")]
pub type uintptr_t = u32;

#[cfg(target_pointer_width = "64")]
pub type ssize_t = i64;
#[cfg(target_pointer_width = "32")]
pub type ssize_t = i32;

#[cfg(target_pointer_width = "64")]
pub type ptrdiff_t = i64;
#[cfg(target_pointer_width = "32")]
pub type ptrdiff_t = i32;

#[cfg(target_pointer_width = "64")]
pub type intptr_t = i64;
#[cfg(target_pointer_width = "32")]
pub type intptr_t = i32;

#[cfg(windows)]
pub type wchar_t = u16;
#[cfg(all(
    not(windows),
    any(target_arch = "x86_64", target_arch = "x86", target_os = "macos")
))]
pub type wchar_t = i32;
#[cfg(all(
    not(windows),
    not(any(target_arch = "x86_64", target_arch = "x86", target_os = "macos"))
))]
pub type wchar_t = u32;

pub type intmax_t = i64;
pub type uintmax_t = u64;
pub type off64_t = i64;
pub type pid_t = i32;
pub type uid_t = u32;
pub type gid_t = u32;

#[cfg(windows)]
pub type socklen_t = i32;
#[cfg(not(windows))]
pub type socklen_t = u32;

#[cfg(windows)]
pub type wint_t = u16;
#[cfg(any(target_os = "macos", target_os = "freebsd"))]
pub type wint_t = i32;
#[cfg(not(any(windows, target_os = "macos", target_os = "freebsd")))]
pub type wint_t = u32;

#[cfg(target_os = "macos")]
pub type clock_t = u64;
#[cfg(all(
    not(target_os = "macos"),
    any(windows, target_os = "freebsd", target_pointer_width = "32")
))]
pub type clock_t = i32;
#[cfg(not(any(
    target_os = "macos",
    windows,
    target_os = "freebsd",
    target_pointer_width = "32"
)))]
pub type clock_t = i64;

#[cfg(any(target_os = "macos", target_os = "freebsd"))]
pub type mode_t = u16;
#[cfg(not(any(target_os = "macos", target_os = "freebsd")))]
pub type mode_t = u32;

#[cfg(target_os = "macos")]
pub type dev_t = i32;
#[cfg(any(windows, all(target_os = "android", target_pointer_width = "32")))]
pub type dev_t = u32;
#[cfg(not(any(
    target_os = "macos",
    windows,
    all(target_os = "android", target_pointer_width = "32")
)))]
pub type dev_t = u64;

#[cfg(windows)]
pub type ino_t = u16;
#[cfg(all(
    not(windows),
    any(
        all(target_os = "macos", target_arch = "x86_64"),
        all(
            target_pointer_width = "32",
            any(target_env = "gnu", target_os = "android")
        )
    )
))]
pub type ino_t = u32;
#[cfg(not(any(
    windows,
    all(target_os = "macos", target_arch = "x86_64"),
    all(
        target_pointer_width = "32",
        any(target_env = "gnu", target_os = "android")
    )
)))]
pub type ino_t = u64;

#[cfg(target_os = "macos")]
pub type nlink_t = u16;
#[cfg(any(
    target_os = "freebsd",
    all(target_os = "linux", target_arch = "x86_64")
))]
pub type nlink_t = u64;
#[cfg(not(any(
    target_os = "macos",
    target_os = "freebsd",
    all(target_os = "linux", target_arch = "x86_64")
)))]
pub type nlink_t = u32;

pub struct Guard<'a>(pub &'a mut dyn FnMut());

impl Drop for Guard<'_> {
    #[inline]
    fn drop(&mut self) {
        (self.0)()
    }
}

#[inline(always)]
pub fn opaque_is_null<T: ?Sized>(pointer: *const T) -> bool {
    let mut address = pointer.cast::<u8>();
    if core::intrinsics::is_val_statically_known(address) {
        return address.is_null();
    }
    unsafe {
        core::arch::asm!(
            "/* {0} */",
            inout(reg) address,
            options(pure, nomem, nostack, preserves_flags)
        )
    };
    address.is_null()
}

#[doc(hidden)]
pub unsafe fn to_chunk<T: Copy, C: Copy>(value: T) -> C {
    unsafe { resize(value) }
}

#[doc(hidden)]
pub unsafe fn from_chunk<C: Copy, T: Copy>(chunk: C) -> T {
    unsafe { resize(chunk) }
}

unsafe fn resize<From: Copy, To: Copy>(value: From) -> To {
    let size = const {
        if size_of::<From>() < size_of::<To>() {
            size_of::<From>()
        } else {
            size_of::<To>()
        }
    };
    let mut resized = core::mem::MaybeUninit::<To>::zeroed();
    unsafe {
        core::ptr::from_ref(&value)
            .cast::<u8>()
            .copy_to_nonoverlapping(resized.as_mut_ptr().cast(), size);
        resized.assume_init()
    }
}

#[repr(C)]
#[derive(Clone, Copy)]
pub struct Chunks2<A, B>(pub A, pub B);

#[repr(C)]
#[derive(Clone, Copy)]
pub struct Chunks3<A, B, C>(pub A, pub B, pub C);

#[repr(C)]
#[derive(Clone, Copy)]
pub struct Chunks4<A, B, C, D>(pub A, pub B, pub C, pub D);

#[repr(C)]
#[derive(Clone, Copy)]
pub struct ArmRecord<T>(pub T);

#[repr(C)]
pub struct ArmPadded<T>(pub T, pub u16);

#[cfg(any(target_arch = "x86", target_arch = "x86_64"))]
#[repr(C)]
#[derive(Clone, Copy)]
pub union EmptyReturn {
    pub empty: (),
    storage: core::mem::MaybeUninit<[u8; 3]>,
}
