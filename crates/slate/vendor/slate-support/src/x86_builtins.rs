#[cfg(target_arch = "x86")]
use core::arch::x86 as arch;
#[cfg(target_arch = "x86_64")]
use core::arch::x86_64 as arch;

#[inline]
pub fn __builtin_ia32_tzcnt_u16(x: u16) -> u16 {
    x.trailing_zeros() as u16
}

#[inline]
pub fn __builtin_ia32_tzcnt_u32(x: u32) -> u32 {
    x.trailing_zeros()
}

#[cfg(target_arch = "x86_64")]
#[inline]
pub fn __builtin_ia32_tzcnt_u64(x: u64) -> u64 {
    x.trailing_zeros() as u64
}

#[inline]
pub fn __builtin_ia32_lzcnt_u16(x: u16) -> u16 {
    x.leading_zeros() as u16
}

#[inline]
pub fn __builtin_ia32_lzcnt_u32(x: u32) -> u32 {
    x.leading_zeros()
}

#[cfg(target_arch = "x86_64")]
#[inline]
pub fn __builtin_ia32_lzcnt_u64(x: u64) -> u64 {
    x.leading_zeros() as u64
}

#[inline]
#[target_feature(enable = "bmi2")]
pub unsafe fn __builtin_ia32_pdep_si(x: u32, mask: u32) -> u32 {
    arch::_pdep_u32(x, mask)
}

#[inline]
#[target_feature(enable = "bmi2")]
pub unsafe fn __builtin_ia32_pext_si(x: u32, mask: u32) -> u32 {
    arch::_pext_u32(x, mask)
}

#[cfg(target_arch = "x86_64")]
#[inline]
#[target_feature(enable = "bmi2")]
pub unsafe fn __builtin_ia32_pdep_di(x: u64, mask: u64) -> u64 {
    arch::_pdep_u64(x, mask)
}

#[cfg(target_arch = "x86_64")]
#[inline]
#[target_feature(enable = "bmi2")]
pub unsafe fn __builtin_ia32_pext_di(x: u64, mask: u64) -> u64 {
    arch::_pext_u64(x, mask)
}

#[inline]
pub unsafe fn __builtin_ia32_addcarryx_u32(carry: u8, a: u32, b: u32, out: *mut u32) -> u8 {
    unsafe { arch::_addcarry_u32(carry, a, b, &mut *out) }
}

#[inline]
pub unsafe fn __builtin_ia32_subborrow_u32(borrow: u8, a: u32, b: u32, out: *mut u32) -> u8 {
    unsafe { arch::_subborrow_u32(borrow, a, b, &mut *out) }
}

#[cfg(target_arch = "x86_64")]
#[inline]
pub unsafe fn __builtin_ia32_addcarryx_u64(carry: u8, a: u64, b: u64, out: *mut u64) -> u8 {
    unsafe { arch::_addcarry_u64(carry, a, b, &mut *out) }
}

#[cfg(target_arch = "x86_64")]
#[inline]
pub unsafe fn __builtin_ia32_subborrow_u64(borrow: u8, a: u64, b: u64, out: *mut u64) -> u8 {
    unsafe { arch::_subborrow_u64(borrow, a, b, &mut *out) }
}

#[inline]
#[target_feature(enable = "rdrand")]
pub unsafe fn __builtin_ia32_rdrand16_step(out: *mut u16) -> u32 {
    unsafe { arch::_rdrand16_step(&mut *out) as u32 }
}

#[inline]
#[target_feature(enable = "rdrand")]
pub unsafe fn __builtin_ia32_rdrand32_step(out: *mut u32) -> u32 {
    unsafe { arch::_rdrand32_step(&mut *out) as u32 }
}

#[cfg(target_arch = "x86_64")]
#[inline]
#[target_feature(enable = "rdrand")]
pub unsafe fn __builtin_ia32_rdrand64_step(out: *mut u64) -> u32 {
    unsafe { arch::_rdrand64_step(&mut *out) as u32 }
}

#[inline]
#[target_feature(enable = "rdseed")]
pub unsafe fn __builtin_ia32_rdseed16_step(out: *mut u16) -> u32 {
    unsafe { arch::_rdseed16_step(&mut *out) as u32 }
}

#[inline]
#[target_feature(enable = "rdseed")]
pub unsafe fn __builtin_ia32_rdseed32_step(out: *mut u32) -> u32 {
    unsafe { arch::_rdseed32_step(&mut *out) as u32 }
}

#[cfg(target_arch = "x86_64")]
#[inline]
#[target_feature(enable = "rdseed")]
pub unsafe fn __builtin_ia32_rdseed64_step(out: *mut u64) -> u32 {
    unsafe { arch::_rdseed64_step(&mut *out) as u32 }
}

#[inline]
pub unsafe fn __builtin_ia32_rdtscp(aux: *mut u32) -> u64 {
    unsafe { arch::__rdtscp(&mut *aux) }
}

#[cfg(target_feature = "sse2")]
#[inline]
pub unsafe fn __builtin_ia32_movnti(dst: *mut i32, value: i32) {
    unsafe { arch::_mm_stream_si32(dst, value) }
}

#[cfg(all(target_arch = "x86_64", target_feature = "sse2"))]
#[inline]
pub unsafe fn __builtin_ia32_movnti64(dst: *mut i64, value: i64) {
    unsafe { arch::_mm_stream_si64(dst, value) }
}

macro_rules! xsave_builtins {
    ($($(#[$cfg:meta])* $builtin:ident => $arch:ident, $feature:literal;)*) => {$(
        $(#[$cfg])*
        #[inline]
        #[target_feature(enable = $feature)]
        pub unsafe fn $builtin(area: *mut core::ffi::c_void, mask: u64) {
            unsafe { arch::$arch(area.cast(), mask) }
        }
    )*};
}

xsave_builtins! {
    __builtin_ia32_xsave => _xsave, "xsave";
    __builtin_ia32_xrstor => _xrstor, "xsave";
    __builtin_ia32_xsaveopt => _xsaveopt, "xsaveopt";
    __builtin_ia32_xsavec => _xsavec, "xsavec";
    __builtin_ia32_xsaves => _xsaves, "xsaves";
    __builtin_ia32_xrstors => _xrstors, "xsaves";
    #[cfg(target_arch = "x86_64")] __builtin_ia32_xsave64 => _xsave64, "xsave";
    #[cfg(target_arch = "x86_64")] __builtin_ia32_xrstor64 => _xrstor64, "xsave";
    #[cfg(target_arch = "x86_64")] __builtin_ia32_xsaveopt64 => _xsaveopt64, "xsaveopt";
    #[cfg(target_arch = "x86_64")] __builtin_ia32_xsavec64 => _xsavec64, "xsavec";
    #[cfg(target_arch = "x86_64")] __builtin_ia32_xsaves64 => _xsaves64, "xsaves";
    #[cfg(target_arch = "x86_64")] __builtin_ia32_xrstors64 => _xrstors64, "xsaves";
}
