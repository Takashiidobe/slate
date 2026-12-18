#[repr(C, packed)]
#[derive(Clone, Copy)]
pub struct SysvMemoryBytes<T: Copy>(u8, u16, T);

macro_rules! sysv_memory {
    ($($name:ident = $align:literal),*) => {$(
        #[repr(C, align($align))]
        #[derive(Clone, Copy)]
        pub struct $name<T: Copy>(SysvMemoryBytes<T>);
    )*};
}

sysv_memory!(SysvMemory1 = 1, SysvMemory2 = 2, SysvMemory4 = 4, SysvMemory8 = 8, SysvMemory16 = 16);
