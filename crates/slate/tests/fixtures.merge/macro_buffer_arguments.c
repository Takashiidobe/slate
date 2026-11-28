#include <stdio.h>
#include <string.h>

struct record {
    int type;
    int anchor;
};

#define MEM_INIT(p, v, s) memset((p), (v), (s))
#define EVENT_INIT(event, t) (memset(&(event), 0, sizeof(struct record)), (event).type = (t))
#define ALIAS_INIT(event, t, a) (EVENT_INIT((event), (t)), (event).anchor = (a))

static int fill_bytes(const unsigned char *src) {
    unsigned char v[8];
    MEM_INIT(v, *src, 8);
    return v[3] + v[7];
}

static void init(struct record *event) {
    ALIAS_INIT(*event, 3, 4);
}

int main(void) {
    unsigned char src = 7;
    struct record e;
    init(&e);
    printf("%d %d %d\n", fill_bytes(&src), e.type, e.anchor);
    return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}target linux-x86_64: 1 compiles
// CHECK-NEXT:   macro_buffer_arguments.c: [] 1 compiled
// CHECK-NEXT: target windows-x86_64: 1 compiles
// CHECK-NEXT:   macro_buffer_arguments.c: [] 1 compiled
// CHECK-NEXT: total: 2 compiles across 2 targets
// CHECK-NEXT: unit macro_buffer_arguments: 11 items, 2 gated, 0 duplicated functions
// CHECK-NEXT:   spliced fn:__slate_main: 2 variants
// CHECK-NEXT: macros: 3 function-like, 2 lifted at least once (expansions counted per distinct compile)
// CHECK-NEXT:   inline hoist_split_region: 2
// CHECK-NEXT:   macro ALIAS_INIT: 2 lifted, inline:
// CHECK-NEXT:   macro EVENT_INIT: 0 lifted, inline: hoist_split_region 2
// CHECK-NEXT:   macro MEM_INIT: 2 lifted, inline:
// CHECK-NEXT: projection: 12 checked, 0 not translatable, 0 mismatches
// CHECK-NEXT: signatures: 0 shared symbols, 0 mismatches
// CHECK-NEXT: exit: 0
// CHECK-NEXT: file main.rs
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(not(any(all(target_arch = "x86_64", target_os = "linux", target_env = "gnu"), all(target_arch = "x86_64", windows, target_env = "msvc"))))]
// CHECK-NEXT: compile_error!("this crate was not translated for this target");
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(windows)]
// CHECK-NEXT: mod __slate_oldnames {
// CHECK-NEXT:     #[link(name = "oldnames")]
// CHECK-NEXT:     unsafe extern "C" {}
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(windows)]
// CHECK-NEXT: unsafe extern "C" {
// CHECK-NEXT:     fn fflush(_0: *mut slate_support::FILE) -> i32;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct record {
// CHECK-NEXT:     r#type: i32,
// CHECK-NEXT:     anchor: i32,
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
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut src: u8 = 7;
// CHECK-NEXT:     let mut e: record = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     init(core::ptr::addr_of_mut!(e));
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"%d %d %d\n".as_ptr(),
// CHECK-NEXT:                 fill_bytes(core::ptr::addr_of_mut!(src) as *const u8),
// CHECK-NEXT:                 e.r#type,
// CHECK-NEXT:                 e.anchor,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         unsafe { fflush(core::ptr::null_mut()) };
// CHECK-NEXT:     }
// CHECK-NEXT:     #[cfg(unix)]
// CHECK-NEXT:     {
// CHECK-NEXT:         println!(
// CHECK-NEXT:             "{} {} {}",
// CHECK-NEXT:             fill_bytes(core::ptr::addr_of_mut!(src) as *const u8),
// CHECK-NEXT:             e.r#type,
// CHECK-NEXT:             e.anchor
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     0
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn fill_bytes(src: *const u8) -> i32 {
// CHECK-NEXT:     let mut v: [u8; 8] = [0u8; 8];
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         MEM_INIT!(v.as_mut_ptr(), *src, 8i32);
// CHECK-NEXT:     }
// CHECK-NEXT:     (v[3] as i32) + (v[7] as i32)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn init(event: *mut record) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         ALIAS_INIT!(*event, 3i32, 4i32);
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! ALIAS_INIT {
// CHECK-NEXT:     ($event:expr, $t:expr, $a:expr) => {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::ptr::write_bytes(
// CHECK-NEXT:                 ((core::ptr::addr_of_mut!($event) as *mut ()) as *mut core::ffi::c_void)
// CHECK-NEXT:                     as *mut u8,
// CHECK-NEXT:                 (0i32 as i32) as u8,
// CHECK-NEXT:                 ((core::mem::size_of::<record>() as size_t) as usize) as usize,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         $event.r#type = $t;
// CHECK-NEXT:         $event.anchor = $a;
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! MEM_INIT {
// CHECK-NEXT:     ($p:expr, $v:expr, $s:expr) => {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::ptr::write_bytes(
// CHECK-NEXT:                 ((($p) as *mut ()) as *mut core::ffi::c_void) as *mut u8,
// CHECK-NEXT:                 ((($v) as i32) as i32) as u8,
// CHECK-NEXT:                 ((($s) as size_t) as usize) as usize,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: use core::ffi::c_char;
// CHECK-NEXT: use slate_support::size_t;
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
