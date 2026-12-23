use core::cell::RefCell;
use core::ffi::CStr;
use core::fmt::{self, Alignment, Display, Formatter, Write as _};
#[cfg(not(windows))]
use std::io::Write as _;
use std::vec::Vec;

#[derive(Clone, Copy)]
enum Source {
    Text(*const u8),
    Byte(u8),
}

#[derive(Clone, Copy)]
pub struct CPrinted(Source);

#[inline]
pub unsafe fn c_text<T>(text: *const T) -> CPrinted {
    CPrinted(Source::Text(text.cast()))
}

#[inline]
pub fn c_byte(byte: u8) -> CPrinted {
    CPrinted(Source::Byte(byte))
}

#[doc(hidden)]
#[derive(Default)]
pub struct CPrintBuffer(RefCell<Vec<u8>>);

#[doc(hidden)]
pub struct BufferedBytes<'a> {
    source: Source,
    buffer: &'a CPrintBuffer,
}

#[doc(hidden)]
pub trait PrintArgument {
    #[inline]
    fn print_in<'a>(&'a self, _buffer: &'a CPrintBuffer) -> &'a Self {
        self
    }
}

impl<T> PrintArgument for T {}

impl CPrinted {
    #[doc(hidden)]
    #[inline]
    pub fn print_in<'a>(&self, buffer: &'a CPrintBuffer) -> BufferedBytes<'a> {
        BufferedBytes {
            source: self.0,
            buffer,
        }
    }
}

impl CPrintBuffer {
    fn extend(&self, bytes: &[u8]) {
        self.0.borrow_mut().extend_from_slice(bytes);
    }

    pub fn format(&self, arguments: fmt::Arguments<'_>) {
        let _ = (&mut &*self).write_fmt(arguments);
    }

    #[cfg(not(windows))]
    pub fn print(self) {
        let _ = std::io::stdout().write_all(&self.0.into_inner());
    }

    #[cfg(not(windows))]
    pub fn eprint(self) {
        let _ = std::io::stderr().write_all(&self.0.into_inner());
    }

    #[cfg(windows)]
    pub fn print(self) {
        write_in_text_mode(&self.0.into_inner(), crate::stdout());
    }

    #[cfg(windows)]
    pub fn eprint(self) {
        write_in_text_mode(&self.0.into_inner(), crate::stderr());
    }
}

#[cfg(windows)]
fn write_in_text_mode(bytes: &[u8], stream: *mut crate::FILE) {
    unsafe {
        crate::fwrite(bytes.as_ptr().cast(), 1, bytes.len(), stream);
        crate::fflush(stream);
    }
}

impl fmt::Write for &CPrintBuffer {
    fn write_str(&mut self, text: &str) -> fmt::Result {
        self.extend(text.as_bytes());
        Ok(())
    }
}

unsafe fn text_bytes<'a>(text: *const u8, limit: Option<usize>) -> &'a [u8] {
    if text.is_null() {
        let null = b"(null)";
        return match limit {
            Some(limit) if limit < null.len() => {
                if cfg!(windows) {
                    &null[..limit]
                } else {
                    &[]
                }
            }
            _ => null,
        };
    }
    let length = match limit {
        Some(limit) => (0..limit)
            .find(|&index| unsafe { *text.add(index) } == 0)
            .unwrap_or(limit),
        None => unsafe { CStr::from_ptr(text.cast()) }.count_bytes(),
    };
    unsafe { core::slice::from_raw_parts(text, length) }
}

impl Display for BufferedBytes<'_> {
    fn fmt(&self, f: &mut Formatter<'_>) -> fmt::Result {
        let byte;
        let bytes = match self.source {
            Source::Text(text) => unsafe { text_bytes(text, f.precision()) },
            Source::Byte(value) => {
                byte = [value];
                &byte
            }
        };
        let padding = f.width().unwrap_or(0).saturating_sub(bytes.len());
        let left = matches!(f.align(), Some(Alignment::Left));
        let mut buffer = self.buffer.0.borrow_mut();
        let end = buffer.len() + padding;
        if !left {
            buffer.resize(end, b' ');
        }
        buffer.extend_from_slice(bytes);
        if left {
            buffer.resize(end + bytes.len(), b' ');
        }
        Ok(())
    }
}

#[doc(hidden)]
#[macro_export]
macro_rules! __c_print {
    ($print:ident, $format:expr $(, $argument:expr)*) => {{
        #[allow(unused_imports)]
        use $crate::PrintArgument as _;
        let __slate_buffer = $crate::CPrintBuffer::default();
        __slate_buffer.format(::core::format_args!($format $(, (&$argument).print_in(&__slate_buffer))*));
        __slate_buffer.$print();
    }};
}

#[macro_export]
macro_rules! c_print {
    ($format:literal $(, $argument:expr)* $(,)?) => {
        $crate::__c_print!(print, $format $(, $argument)*)
    };
}

#[macro_export]
macro_rules! c_println {
    () => {
        $crate::__c_print!(print, "\n")
    };
    ($format:literal $(, $argument:expr)* $(,)?) => {
        $crate::__c_print!(print, ::core::concat!($format, "\n") $(, $argument)*)
    };
}

#[macro_export]
macro_rules! c_eprint {
    ($format:literal $(, $argument:expr)* $(,)?) => {
        $crate::__c_print!(eprint, $format $(, $argument)*)
    };
}

#[macro_export]
macro_rules! c_eprintln {
    () => {
        $crate::__c_print!(eprint, "\n")
    };
    ($format:literal $(, $argument:expr)* $(,)?) => {
        $crate::__c_print!(eprint, ::core::concat!($format, "\n") $(, $argument)*)
    };
}
