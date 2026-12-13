use arch::{__m128, __m128d, __m128i};
#[cfg(target_arch = "x86")]
use core::arch::x86 as arch;
#[cfg(target_arch = "x86_64")]
use core::arch::x86_64 as arch;

#[derive(Clone, Copy)]
#[repr(transparent)]
pub struct __m64(u64);

#[inline]
fn lanes<T: Copy, const N: usize>(v: __m64) -> [T; N] {
    const { assert!(size_of::<[T; N]>() == 8) };
    unsafe { core::mem::transmute_copy(&v.0) }
}

#[inline]
fn pack<T: Copy, const N: usize>(r: [T; N]) -> __m64 {
    const { assert!(size_of::<[T; N]>() == 8) };
    __m64(unsafe { core::mem::transmute_copy(&r) })
}

#[inline]
fn map<T: Copy, const N: usize>(a: __m64, f: impl Fn(T) -> T) -> __m64 {
    let a: [T; N] = lanes(a);
    pack::<T, N>(core::array::from_fn(|i| f(a[i])))
}

#[inline]
fn zip<T: Copy, const N: usize>(a: __m64, b: __m64, f: impl Fn(T, T) -> T) -> __m64 {
    let (a, b): ([T; N], [T; N]) = (lanes(a), lanes(b));
    pack::<T, N>(core::array::from_fn(|i| f(a[i], b[i])))
}

#[inline]
fn low64(v: __m128i) -> __m64 {
    __m64(unsafe { core::mem::transmute::<__m128i, [u64; 2]>(v) }[0])
}

#[inline]
fn widen(v: __m64) -> __m128i {
    unsafe { core::mem::transmute::<[u64; 2], __m128i>([v.0, 0]) }
}

#[inline]
fn shl<T: Copy + Default, const N: usize>(
    a: __m64,
    count: u64,
    bits: u64,
    f: impl Fn(T, u32) -> T,
) -> __m64 {
    if count >= bits {
        pack::<T, N>([T::default(); N])
    } else {
        map::<T, N>(a, |x| f(x, count as u32))
    }
}

#[inline]
fn sra<T: Copy, const N: usize>(a: __m64, count: u64, bits: u64, f: impl Fn(T, u32) -> T) -> __m64 {
    let count = count.min(bits - 1) as u32;
    map::<T, N>(a, |x| f(x, count))
}

#[inline]
fn mask<T: Copy + Default, const N: usize>(
    a: __m64,
    b: __m64,
    ones: T,
    f: impl Fn(T, T) -> bool,
) -> __m64 {
    zip::<T, N>(a, b, |x, y| if f(x, y) { ones } else { T::default() })
}

#[inline]
pub fn _m_empty() {}

#[inline]
pub fn _m_from_int(i: i32) -> __m64 {
    __m64(i as u32 as u64)
}

#[inline]
pub fn _m_to_int(m: __m64) -> i32 {
    m.0 as u32 as i32
}

#[inline]
pub fn _m_packsswb(a: __m64, b: __m64) -> __m64 {
    let (a, b): ([i16; 4], [i16; 4]) = (lanes(a), lanes(b));
    pack(core::array::from_fn::<i8, 8, _>(|i| {
        let x = if i < 4 { a[i] } else { b[i - 4] };
        x.clamp(i8::MIN as i16, i8::MAX as i16) as i8
    }))
}

#[inline]
pub fn _m_packssdw(a: __m64, b: __m64) -> __m64 {
    let (a, b): ([i32; 2], [i32; 2]) = (lanes(a), lanes(b));
    pack(core::array::from_fn::<i16, 4, _>(|i| {
        let x = if i < 2 { a[i] } else { b[i - 2] };
        x.clamp(i16::MIN as i32, i16::MAX as i32) as i16
    }))
}

#[inline]
pub fn _m_packuswb(a: __m64, b: __m64) -> __m64 {
    let (a, b): ([i16; 4], [i16; 4]) = (lanes(a), lanes(b));
    pack(core::array::from_fn::<u8, 8, _>(|i| {
        let x = if i < 4 { a[i] } else { b[i - 4] };
        x.clamp(0, u8::MAX as i16) as u8
    }))
}

#[inline]
fn interleave<T: Copy, const N: usize>(a: __m64, b: __m64, high: bool) -> __m64 {
    let (a, b): ([T; N], [T; N]) = (lanes(a), lanes(b));
    let base = if high { N / 2 } else { 0 };
    pack::<T, N>(core::array::from_fn(|i| {
        if i % 2 == 0 {
            a[base + i / 2]
        } else {
            b[base + i / 2]
        }
    }))
}

#[inline]
pub fn _m_punpckhbw(a: __m64, b: __m64) -> __m64 {
    interleave::<u8, 8>(a, b, true)
}

#[inline]
pub fn _m_punpckhwd(a: __m64, b: __m64) -> __m64 {
    interleave::<u16, 4>(a, b, true)
}

#[inline]
pub fn _m_punpckhdq(a: __m64, b: __m64) -> __m64 {
    interleave::<u32, 2>(a, b, true)
}

#[inline]
pub fn _m_punpcklbw(a: __m64, b: __m64) -> __m64 {
    interleave::<u8, 8>(a, b, false)
}

#[inline]
pub fn _m_punpcklwd(a: __m64, b: __m64) -> __m64 {
    interleave::<u16, 4>(a, b, false)
}

#[inline]
pub fn _m_punpckldq(a: __m64, b: __m64) -> __m64 {
    interleave::<u32, 2>(a, b, false)
}

#[inline]
pub fn _m_paddb(a: __m64, b: __m64) -> __m64 {
    zip::<u8, 8>(a, b, u8::wrapping_add)
}

#[inline]
pub fn _m_paddw(a: __m64, b: __m64) -> __m64 {
    zip::<u16, 4>(a, b, u16::wrapping_add)
}

#[inline]
pub fn _m_paddd(a: __m64, b: __m64) -> __m64 {
    zip::<u32, 2>(a, b, u32::wrapping_add)
}

#[inline]
pub fn _m_paddsb(a: __m64, b: __m64) -> __m64 {
    zip::<i8, 8>(a, b, i8::saturating_add)
}

#[inline]
pub fn _m_paddsw(a: __m64, b: __m64) -> __m64 {
    zip::<i16, 4>(a, b, i16::saturating_add)
}

#[inline]
pub fn _m_paddusb(a: __m64, b: __m64) -> __m64 {
    zip::<u8, 8>(a, b, u8::saturating_add)
}

#[inline]
pub fn _m_paddusw(a: __m64, b: __m64) -> __m64 {
    zip::<u16, 4>(a, b, u16::saturating_add)
}

#[inline]
pub fn _m_psubb(a: __m64, b: __m64) -> __m64 {
    zip::<u8, 8>(a, b, u8::wrapping_sub)
}

#[inline]
pub fn _m_psubw(a: __m64, b: __m64) -> __m64 {
    zip::<u16, 4>(a, b, u16::wrapping_sub)
}

#[inline]
pub fn _m_psubd(a: __m64, b: __m64) -> __m64 {
    zip::<u32, 2>(a, b, u32::wrapping_sub)
}

#[inline]
pub fn _m_psubsb(a: __m64, b: __m64) -> __m64 {
    zip::<i8, 8>(a, b, i8::saturating_sub)
}

#[inline]
pub fn _m_psubsw(a: __m64, b: __m64) -> __m64 {
    zip::<i16, 4>(a, b, i16::saturating_sub)
}

#[inline]
pub fn _m_psubusb(a: __m64, b: __m64) -> __m64 {
    zip::<u8, 8>(a, b, u8::saturating_sub)
}

#[inline]
pub fn _m_psubusw(a: __m64, b: __m64) -> __m64 {
    zip::<u16, 4>(a, b, u16::saturating_sub)
}

#[inline]
pub fn _m_pmaddwd(a: __m64, b: __m64) -> __m64 {
    let (a, b): ([i16; 4], [i16; 4]) = (lanes(a), lanes(b));
    let product = |i: usize| a[i] as i32 * b[i] as i32;
    pack(core::array::from_fn::<i32, 2, _>(|i| {
        product(2 * i).wrapping_add(product(2 * i + 1))
    }))
}

#[inline]
pub fn _m_pmulhw(a: __m64, b: __m64) -> __m64 {
    zip::<i16, 4>(a, b, |x, y| ((x as i32 * y as i32) >> 16) as i16)
}

#[inline]
pub fn _m_pmullw(a: __m64, b: __m64) -> __m64 {
    zip::<u16, 4>(a, b, u16::wrapping_mul)
}

#[inline]
pub fn _m_psllw(a: __m64, count: __m64) -> __m64 {
    shl::<u16, 4>(a, count.0, 16, |x, n| x << n)
}

#[inline]
pub fn _m_psllwi(a: __m64, count: i32) -> __m64 {
    shl::<u16, 4>(a, count as u32 as u64, 16, |x, n| x << n)
}

#[inline]
pub fn _m_pslld(a: __m64, count: __m64) -> __m64 {
    shl::<u32, 2>(a, count.0, 32, |x, n| x << n)
}

#[inline]
pub fn _m_pslldi(a: __m64, count: i32) -> __m64 {
    shl::<u32, 2>(a, count as u32 as u64, 32, |x, n| x << n)
}

#[inline]
pub fn _m_psllq(a: __m64, count: __m64) -> __m64 {
    shl::<u64, 1>(a, count.0, 64, |x, n| x << n)
}

#[inline]
pub fn _m_psllqi(a: __m64, count: i32) -> __m64 {
    shl::<u64, 1>(a, count as u32 as u64, 64, |x, n| x << n)
}

#[inline]
pub fn _m_psrlw(a: __m64, count: __m64) -> __m64 {
    shl::<u16, 4>(a, count.0, 16, |x, n| x >> n)
}

#[inline]
pub fn _m_psrlwi(a: __m64, count: i32) -> __m64 {
    shl::<u16, 4>(a, count as u32 as u64, 16, |x, n| x >> n)
}

#[inline]
pub fn _m_psrld(a: __m64, count: __m64) -> __m64 {
    shl::<u32, 2>(a, count.0, 32, |x, n| x >> n)
}

#[inline]
pub fn _m_psrldi(a: __m64, count: i32) -> __m64 {
    shl::<u32, 2>(a, count as u32 as u64, 32, |x, n| x >> n)
}

#[inline]
pub fn _m_psrlq(a: __m64, count: __m64) -> __m64 {
    shl::<u64, 1>(a, count.0, 64, |x, n| x >> n)
}

#[inline]
pub fn _m_psrlqi(a: __m64, count: i32) -> __m64 {
    shl::<u64, 1>(a, count as u32 as u64, 64, |x, n| x >> n)
}

#[inline]
pub fn _m_psraw(a: __m64, count: __m64) -> __m64 {
    sra::<i16, 4>(a, count.0, 16, |x, n| x >> n)
}

#[inline]
pub fn _m_psrawi(a: __m64, count: i32) -> __m64 {
    sra::<i16, 4>(a, count as u32 as u64, 16, |x, n| x >> n)
}

#[inline]
pub fn _m_psrad(a: __m64, count: __m64) -> __m64 {
    sra::<i32, 2>(a, count.0, 32, |x, n| x >> n)
}

#[inline]
pub fn _m_psradi(a: __m64, count: i32) -> __m64 {
    sra::<i32, 2>(a, count as u32 as u64, 32, |x, n| x >> n)
}

#[inline]
pub fn _m_pand(a: __m64, b: __m64) -> __m64 {
    __m64(a.0 & b.0)
}

#[inline]
pub fn _m_pandn(a: __m64, b: __m64) -> __m64 {
    __m64(!a.0 & b.0)
}

#[inline]
pub fn _m_por(a: __m64, b: __m64) -> __m64 {
    __m64(a.0 | b.0)
}

#[inline]
pub fn _m_pxor(a: __m64, b: __m64) -> __m64 {
    __m64(a.0 ^ b.0)
}

#[inline]
pub fn _m_pcmpeqb(a: __m64, b: __m64) -> __m64 {
    mask::<i8, 8>(a, b, -1, |x, y| x == y)
}

#[inline]
pub fn _m_pcmpeqw(a: __m64, b: __m64) -> __m64 {
    mask::<i16, 4>(a, b, -1, |x, y| x == y)
}

#[inline]
pub fn _m_pcmpeqd(a: __m64, b: __m64) -> __m64 {
    mask::<i32, 2>(a, b, -1, |x, y| x == y)
}

#[inline]
pub fn _m_pcmpgtb(a: __m64, b: __m64) -> __m64 {
    mask::<i8, 8>(a, b, -1, |x, y| x > y)
}

#[inline]
pub fn _m_pcmpgtw(a: __m64, b: __m64) -> __m64 {
    mask::<i16, 4>(a, b, -1, |x, y| x > y)
}

#[inline]
pub fn _m_pcmpgtd(a: __m64, b: __m64) -> __m64 {
    mask::<i32, 2>(a, b, -1, |x, y| x > y)
}

#[inline]
pub fn _mm_setzero_si64() -> __m64 {
    __m64(0)
}

#[inline]
pub fn _mm_set_pi32(i1: i32, i0: i32) -> __m64 {
    pack([i0, i1])
}

#[inline]
pub fn _mm_set_pi16(s3: i16, s2: i16, s1: i16, s0: i16) -> __m64 {
    pack([s0, s1, s2, s3])
}

#[inline]
#[allow(clippy::too_many_arguments)]
pub fn _mm_set_pi8(b7: i8, b6: i8, b5: i8, b4: i8, b3: i8, b2: i8, b1: i8, b0: i8) -> __m64 {
    pack([b0, b1, b2, b3, b4, b5, b6, b7])
}

#[inline]
pub fn _mm_setr_pi32(i1: i32, i0: i32) -> __m64 {
    pack([i1, i0])
}

#[inline]
pub fn _mm_setr_pi16(s3: i16, s2: i16, s1: i16, s0: i16) -> __m64 {
    pack([s3, s2, s1, s0])
}

#[inline]
#[allow(clippy::too_many_arguments)]
pub fn _mm_setr_pi8(b7: i8, b6: i8, b5: i8, b4: i8, b3: i8, b2: i8, b1: i8, b0: i8) -> __m64 {
    pack([b7, b6, b5, b4, b3, b2, b1, b0])
}

#[inline]
pub fn _mm_set1_pi32(i: i32) -> __m64 {
    pack([i; 2])
}

#[inline]
pub fn _mm_set1_pi16(s: i16) -> __m64 {
    pack([s; 4])
}

#[inline]
pub fn _mm_set1_pi8(b: i8) -> __m64 {
    pack([b; 8])
}

#[inline]
pub fn _mm_cvt_ps2pi(a: __m128) -> __m64 {
    low64(unsafe { arch::_mm_cvtps_epi32(a) })
}

#[inline]
pub fn _mm_cvtt_ps2pi(a: __m128) -> __m64 {
    low64(unsafe { arch::_mm_cvttps_epi32(a) })
}

#[inline]
pub fn _mm_cvt_pi2ps(a: __m128, b: __m64) -> __m128 {
    unsafe { arch::_mm_shuffle_ps::<0xe4>(arch::_mm_cvtepi32_ps(widen(b)), a) }
}

#[inline]
fn halves(a: __m128) -> [u64; 2] {
    unsafe { core::mem::transmute(a) }
}

#[inline]
pub unsafe fn _mm_loadh_pi(a: __m128, p: *const __m64) -> __m128 {
    let low = halves(a)[0];
    unsafe { core::mem::transmute([low, p.read_unaligned().0]) }
}

#[inline]
pub unsafe fn _mm_loadl_pi(a: __m128, p: *const __m64) -> __m128 {
    let high = halves(a)[1];
    unsafe { core::mem::transmute([p.read_unaligned().0, high]) }
}

#[inline]
pub unsafe fn _mm_storeh_pi(p: *mut __m64, a: __m128) {
    unsafe { p.write_unaligned(__m64(halves(a)[1])) }
}

#[inline]
pub unsafe fn _mm_storel_pi(p: *mut __m64, a: __m128) {
    unsafe { p.write_unaligned(__m64(halves(a)[0])) }
}

#[inline]
pub unsafe fn _mm_stream_pi(p: *mut __m64, a: __m64) {
    unsafe { p.write_unaligned(a) }
}

#[inline]
pub fn _m_pextrw(a: __m64, n: i32) -> i32 {
    lanes::<u16, 4>(a)[(n & 3) as usize] as i32
}

#[inline]
pub fn _m_pinsrw(a: __m64, d: i32, n: i32) -> __m64 {
    let mut r: [u16; 4] = lanes(a);
    r[(n & 3) as usize] = d as u16;
    pack(r)
}

#[inline]
pub fn _m_pmaxsw(a: __m64, b: __m64) -> __m64 {
    zip::<i16, 4>(a, b, Ord::max)
}

#[inline]
pub fn _m_pmaxub(a: __m64, b: __m64) -> __m64 {
    zip::<u8, 8>(a, b, Ord::max)
}

#[inline]
pub fn _m_pminsw(a: __m64, b: __m64) -> __m64 {
    zip::<i16, 4>(a, b, Ord::min)
}

#[inline]
pub fn _m_pminub(a: __m64, b: __m64) -> __m64 {
    zip::<u8, 8>(a, b, Ord::min)
}

#[inline]
pub fn _m_pmovmskb(a: __m64) -> i32 {
    lanes::<u8, 8>(a)
        .iter()
        .enumerate()
        .fold(0, |bits, (i, x)| bits | (((x >> 7) as i32) << i))
}

#[inline]
pub fn _m_pmulhuw(a: __m64, b: __m64) -> __m64 {
    zip::<u16, 4>(a, b, |x, y| ((x as u32 * y as u32) >> 16) as u16)
}

#[inline]
pub fn _m_pshufw(a: __m64, n: i32) -> __m64 {
    let a: [u16; 4] = lanes(a);
    pack(core::array::from_fn::<u16, 4, _>(|i| {
        a[((n >> (2 * i)) & 3) as usize]
    }))
}

#[inline]
pub unsafe fn _m_maskmovq(a: __m64, mask: __m64, p: *mut core::ffi::c_char) {
    let (a, mask): ([u8; 8], [u8; 8]) = (lanes(a), lanes(mask));
    for i in 0..8 {
        if mask[i] & 0x80 != 0 {
            unsafe { p.add(i).cast::<u8>().write(a[i]) };
        }
    }
}

#[inline]
pub fn _m_pavgb(a: __m64, b: __m64) -> __m64 {
    zip::<u8, 8>(a, b, |x, y| ((x as u16 + y as u16 + 1) >> 1) as u8)
}

#[inline]
pub fn _m_pavgw(a: __m64, b: __m64) -> __m64 {
    zip::<u16, 4>(a, b, |x, y| ((x as u32 + y as u32 + 1) >> 1) as u16)
}

#[inline]
pub fn _m_psadbw(a: __m64, b: __m64) -> __m64 {
    let (a, b): ([u8; 8], [u8; 8]) = (lanes(a), lanes(b));
    __m64((0..8).map(|i| a[i].abs_diff(b[i]) as u64).sum())
}

#[inline]
pub fn _mm_cvtpd_pi32(a: __m128d) -> __m64 {
    low64(unsafe { arch::_mm_cvtpd_epi32(a) })
}

#[inline]
pub fn _mm_cvttpd_pi32(a: __m128d) -> __m64 {
    low64(unsafe { arch::_mm_cvttpd_epi32(a) })
}

#[inline]
pub fn _mm_cvtpi32_pd(a: __m64) -> __m128d {
    unsafe { arch::_mm_cvtepi32_pd(widen(a)) }
}

#[inline]
pub fn _mm_add_si64(a: __m64, b: __m64) -> __m64 {
    __m64(a.0.wrapping_add(b.0))
}

#[inline]
pub fn _mm_sub_si64(a: __m64, b: __m64) -> __m64 {
    __m64(a.0.wrapping_sub(b.0))
}

#[inline]
pub fn _mm_mul_su32(a: __m64, b: __m64) -> __m64 {
    __m64((a.0 as u32 as u64) * (b.0 as u32 as u64))
}

#[inline]
pub fn _mm_set_epi64(q1: __m64, q0: __m64) -> __m128i {
    unsafe { core::mem::transmute([q0.0, q1.0]) }
}

#[inline]
pub fn _mm_setr_epi64(q0: __m64, q1: __m64) -> __m128i {
    _mm_set_epi64(q1, q0)
}

#[inline]
pub fn _mm_set1_epi64(q: __m64) -> __m128i {
    _mm_set_epi64(q, q)
}

#[inline]
pub fn _mm_movpi64_epi64(q: __m64) -> __m128i {
    widen(q)
}

#[inline]
pub fn _mm_movepi64_pi64(q: __m128i) -> __m64 {
    low64(q)
}

#[inline]
pub fn _mm_abs_pi8(a: __m64) -> __m64 {
    map::<i8, 8>(a, i8::wrapping_abs)
}

#[inline]
pub fn _mm_abs_pi16(a: __m64) -> __m64 {
    map::<i16, 4>(a, i16::wrapping_abs)
}

#[inline]
pub fn _mm_abs_pi32(a: __m64) -> __m64 {
    map::<i32, 2>(a, i32::wrapping_abs)
}

#[inline]
pub fn _mm_alignr_pi8(a: __m64, b: __m64, n: i32) -> __m64 {
    let bytes = (n as u32 & 0xff) as u128;
    let concatenated = ((a.0 as u128) << 64) | b.0 as u128;
    __m64(if bytes >= 16 {
        0
    } else {
        (concatenated >> (bytes * 8)) as u64
    })
}

#[inline]
fn horizontal<T: Copy, const N: usize>(a: __m64, b: __m64, f: impl Fn(T, T) -> T) -> __m64 {
    let (a, b): ([T; N], [T; N]) = (lanes(a), lanes(b));
    pack::<T, N>(core::array::from_fn(|i| {
        let source = if i < N / 2 { &a } else { &b };
        let j = 2 * (i % (N / 2));
        f(source[j], source[j + 1])
    }))
}

#[inline]
pub fn _mm_hadd_pi16(a: __m64, b: __m64) -> __m64 {
    horizontal::<i16, 4>(a, b, i16::wrapping_add)
}

#[inline]
pub fn _mm_hadd_pi32(a: __m64, b: __m64) -> __m64 {
    horizontal::<i32, 2>(a, b, i32::wrapping_add)
}

#[inline]
pub fn _mm_hadds_pi16(a: __m64, b: __m64) -> __m64 {
    horizontal::<i16, 4>(a, b, i16::saturating_add)
}

#[inline]
pub fn _mm_hsub_pi16(a: __m64, b: __m64) -> __m64 {
    horizontal::<i16, 4>(a, b, i16::wrapping_sub)
}

#[inline]
pub fn _mm_hsub_pi32(a: __m64, b: __m64) -> __m64 {
    horizontal::<i32, 2>(a, b, i32::wrapping_sub)
}

#[inline]
pub fn _mm_hsubs_pi16(a: __m64, b: __m64) -> __m64 {
    horizontal::<i16, 4>(a, b, i16::saturating_sub)
}

#[inline]
pub fn _mm_maddubs_pi16(a: __m64, b: __m64) -> __m64 {
    let (a, b): ([u8; 8], [i8; 8]) = (lanes(a), lanes(b));
    let product = |i: usize| a[i] as i32 * b[i] as i32;
    pack(core::array::from_fn::<i16, 4, _>(|i| {
        (product(2 * i) + product(2 * i + 1)).clamp(i16::MIN as i32, i16::MAX as i32) as i16
    }))
}

#[inline]
pub fn _mm_mulhrs_pi16(a: __m64, b: __m64) -> __m64 {
    zip::<i16, 4>(a, b, |x, y| {
        ((((x as i32 * y as i32) >> 14) + 1) >> 1) as i16
    })
}

#[inline]
pub fn _mm_shuffle_pi8(a: __m64, b: __m64) -> __m64 {
    let (a, b): ([u8; 8], [u8; 8]) = (lanes(a), lanes(b));
    pack(core::array::from_fn::<u8, 8, _>(|i| {
        if b[i] & 0x80 != 0 {
            0
        } else {
            a[(b[i] & 7) as usize]
        }
    }))
}

#[inline]
fn sign<T: Copy + Ord + Default, const N: usize>(
    a: __m64,
    b: __m64,
    negate: impl Fn(T) -> T,
) -> __m64 {
    zip::<T, N>(a, b, |x, y| match y.cmp(&T::default()) {
        core::cmp::Ordering::Less => negate(x),
        core::cmp::Ordering::Equal => T::default(),
        core::cmp::Ordering::Greater => x,
    })
}

#[inline]
pub fn _mm_sign_pi8(a: __m64, b: __m64) -> __m64 {
    sign::<i8, 8>(a, b, i8::wrapping_neg)
}

#[inline]
pub fn _mm_sign_pi16(a: __m64, b: __m64) -> __m64 {
    sign::<i16, 4>(a, b, i16::wrapping_neg)
}

#[inline]
pub fn _mm_sign_pi32(a: __m64, b: __m64) -> __m64 {
    sign::<i32, 2>(a, b, i32::wrapping_neg)
}

#[inline]
pub fn __emul(a: i32, b: i32) -> i64 {
    a as i64 * b as i64
}

#[inline]
pub fn __emulu(a: u32, b: u32) -> u64 {
    a as u64 * b as u64
}

pub use self::{
    _mm_setr_pi32 as __builtin_ia32_vec_init_v2si,
    _mm_setr_pi16 as __builtin_ia32_vec_init_v4hi,
    _mm_setr_pi8 as __builtin_ia32_vec_init_v8qi,
    _m_packsswb as __builtin_ia32_packsswb,
    _m_packssdw as __builtin_ia32_packssdw,
    _m_packuswb as __builtin_ia32_packuswb,
    _m_punpckhbw as __builtin_ia32_punpckhbw,
    _m_punpckhwd as __builtin_ia32_punpckhwd,
    _m_punpckhdq as __builtin_ia32_punpckhdq,
    _m_punpcklbw as __builtin_ia32_punpcklbw,
    _m_punpcklwd as __builtin_ia32_punpcklwd,
    _m_punpckldq as __builtin_ia32_punpckldq,
    _m_paddb as __builtin_ia32_paddb,
    _m_paddw as __builtin_ia32_paddw,
    _m_paddd as __builtin_ia32_paddd,
    _mm_add_si64 as __builtin_ia32_paddq,
    _m_paddsb as __builtin_ia32_paddsb,
    _m_paddsw as __builtin_ia32_paddsw,
    _m_paddusb as __builtin_ia32_paddusb,
    _m_paddusw as __builtin_ia32_paddusw,
    _m_psubb as __builtin_ia32_psubb,
    _m_psubw as __builtin_ia32_psubw,
    _m_psubd as __builtin_ia32_psubd,
    _mm_sub_si64 as __builtin_ia32_psubq,
    _m_psubsb as __builtin_ia32_psubsb,
    _m_psubsw as __builtin_ia32_psubsw,
    _m_psubusb as __builtin_ia32_psubusb,
    _m_psubusw as __builtin_ia32_psubusw,
    _m_pmaddwd as __builtin_ia32_pmaddwd,
    _m_pmulhw as __builtin_ia32_pmulhw,
    _m_pmullw as __builtin_ia32_pmullw,
    _m_psllw as __builtin_ia32_psllw,
    _m_psllwi as __builtin_ia32_psllwi,
    _m_pslld as __builtin_ia32_pslld,
    _m_pslldi as __builtin_ia32_pslldi,
    _m_psllq as __builtin_ia32_psllq,
    _m_psllqi as __builtin_ia32_psllqi,
    _m_psrlw as __builtin_ia32_psrlw,
    _m_psrlwi as __builtin_ia32_psrlwi,
    _m_psrld as __builtin_ia32_psrld,
    _m_psrldi as __builtin_ia32_psrldi,
    _m_psrlq as __builtin_ia32_psrlq,
    _m_psrlqi as __builtin_ia32_psrlqi,
    _m_psraw as __builtin_ia32_psraw,
    _m_psrawi as __builtin_ia32_psrawi,
    _m_psrad as __builtin_ia32_psrad,
    _m_psradi as __builtin_ia32_psradi,
    _m_pand as __builtin_ia32_pand,
    _m_pandn as __builtin_ia32_pandn,
    _m_por as __builtin_ia32_por,
    _m_pxor as __builtin_ia32_pxor,
    _m_pcmpeqb as __builtin_ia32_pcmpeqb,
    _m_pcmpeqw as __builtin_ia32_pcmpeqw,
    _m_pcmpeqd as __builtin_ia32_pcmpeqd,
    _m_pcmpgtb as __builtin_ia32_pcmpgtb,
    _m_pcmpgtw as __builtin_ia32_pcmpgtw,
    _m_pcmpgtd as __builtin_ia32_pcmpgtd,
    _m_pmaxsw as __builtin_ia32_pmaxsw,
    _m_pmaxub as __builtin_ia32_pmaxub,
    _m_pminsw as __builtin_ia32_pminsw,
    _m_pminub as __builtin_ia32_pminub,
    _m_pmovmskb as __builtin_ia32_pmovmskb,
    _m_pmulhuw as __builtin_ia32_pmulhuw,
    _m_pavgb as __builtin_ia32_pavgb,
    _m_pavgw as __builtin_ia32_pavgw,
    _m_psadbw as __builtin_ia32_psadbw,
    _m_pshufw as __builtin_ia32_pshufw,
    _m_maskmovq as __builtin_ia32_maskmovq,
    _mm_cvt_ps2pi as __builtin_ia32_cvtps2pi,
    _mm_cvtt_ps2pi as __builtin_ia32_cvttps2pi,
    _mm_cvt_pi2ps as __builtin_ia32_cvtpi2ps,
    _mm_abs_pi8 as __builtin_ia32_pabsb,
    _mm_abs_pi16 as __builtin_ia32_pabsw,
    _mm_abs_pi32 as __builtin_ia32_pabsd,
    _mm_hadd_pi16 as __builtin_ia32_phaddw,
    _mm_hadd_pi32 as __builtin_ia32_phaddd,
    _mm_hadds_pi16 as __builtin_ia32_phaddsw,
    _mm_hsub_pi16 as __builtin_ia32_phsubw,
    _mm_hsub_pi32 as __builtin_ia32_phsubd,
    _mm_hsubs_pi16 as __builtin_ia32_phsubsw,
    _mm_maddubs_pi16 as __builtin_ia32_pmaddubsw,
    _mm_mulhrs_pi16 as __builtin_ia32_pmulhrsw,
    _mm_shuffle_pi8 as __builtin_ia32_pshufb,
    _mm_sign_pi8 as __builtin_ia32_psignb,
    _mm_sign_pi16 as __builtin_ia32_psignw,
    _mm_sign_pi32 as __builtin_ia32_psignd,
};

#[inline]
pub fn __builtin_ia32_vec_ext_v2si(a: __m64, n: i32) -> i32 {
    lanes::<i32, 2>(a)[(n & 1) as usize]
}

#[inline]
pub fn __builtin_ia32_vec_ext_v4hi(a: __m64, n: i32) -> i16 {
    lanes::<i16, 4>(a)[(n & 3) as usize]
}

#[inline]
pub fn __builtin_ia32_vec_set_v4hi(a: __m64, d: i16, n: i32) -> __m64 {
    _m_pinsrw(a, d as i32, n)
}

#[inline]
pub unsafe fn __builtin_ia32_movntq(p: *mut u64, a: u64) {
    unsafe { p.write_unaligned(a) }
}

#[inline]
pub fn __builtin_ia32_palignr(a: __m64, b: __m64, bits: i32) -> __m64 {
    _mm_alignr_pi8(a, b, bits >> 3)
}
