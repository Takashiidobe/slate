use core::ffi::{CStr, c_char, c_long, c_longlong};

fn ato(bytes: &[u8]) -> i128 {
    let mut rest = bytes;
    while let [byte, tail @ ..] = rest
        && (byte.is_ascii_whitespace() || *byte == 0x0b)
    {
        rest = tail;
    }
    let negative = rest.first() == Some(&b'-');
    if let [b'+' | b'-', tail @ ..] = rest {
        rest = tail;
    }
    let mut value: i128 = 0;
    for &byte in rest.iter().take_while(|byte| byte.is_ascii_digit()) {
        value = value
            .saturating_mul(10)
            .saturating_add(i128::from(byte - b'0'));
    }
    if negative { -value } else { value }
}

pub unsafe fn __slate_atoi(s: *const c_char) -> i32 {
    let value = ato(unsafe { CStr::from_ptr(s) }.to_bytes());
    value.clamp(i32::MIN.into(), i32::MAX.into()) as i32
}

pub unsafe fn __slate_atol(s: *const c_char) -> c_long {
    let value = ato(unsafe { CStr::from_ptr(s) }.to_bytes());
    value.clamp(c_long::MIN.into(), c_long::MAX.into()) as c_long
}

pub unsafe fn __slate_atoll(s: *const c_char) -> c_longlong {
    let value = ato(unsafe { CStr::from_ptr(s) }.to_bytes());
    value.clamp(c_longlong::MIN.into(), c_longlong::MAX.into()) as c_longlong
}

pub fn __slate_strspn(s: impl AsRef<[u8]>, accept: impl AsRef<[u8]>) -> usize {
    let accept = accept.as_ref();
    s.as_ref()
        .iter()
        .take_while(|byte| accept.contains(byte))
        .count()
}

pub fn __slate_strcspn(s: impl AsRef<[u8]>, reject: impl AsRef<[u8]>) -> usize {
    let reject = reject.as_ref();
    s.as_ref()
        .iter()
        .take_while(|byte| !reject.contains(byte))
        .count()
}

pub fn __slate_c_str<T: sealed::Byte>(bytes: &[T]) -> &CStr {
    let bytes = unsafe { core::slice::from_raw_parts(bytes.as_ptr().cast::<u8>(), bytes.len()) };
    match CStr::from_bytes_until_nul(bytes) {
        Ok(string) => string,
        Err(_) => panic!("C string array without a terminator"),
    }
}

mod sealed {
    pub trait Byte: Copy {
        fn from_byte(byte: u8) -> Self;
    }
    impl Byte for i8 {
        fn from_byte(byte: u8) -> Self {
            byte as i8
        }
    }
    impl Byte for u8 {
        fn from_byte(byte: u8) -> Self {
            byte
        }
    }
}

pub const fn __slate_chars<T: sealed::Byte, const N: usize>(bytes: &[u8; N]) -> [T; N] {
    unsafe { core::mem::transmute_copy(bytes) }
}

pub fn __slate_strcpy<T: sealed::Byte>(dst: &mut [T], src: impl AsRef<[u8]>) {
    let src = src.as_ref();
    for (to, from) in dst[..src.len()].iter_mut().zip(src) {
        *to = T::from_byte(*from);
    }
    dst[src.len()] = T::from_byte(0);
}

pub fn __slate_strcat<T: sealed::Byte>(dst: &mut [T], src: impl AsRef<[u8]>) {
    let end = __slate_c_str(dst).count_bytes();
    __slate_strcpy(&mut dst[end..], src);
}
