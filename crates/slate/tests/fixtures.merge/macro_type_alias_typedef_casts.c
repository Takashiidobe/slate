// merge-extra-targets: musl-x86_64 x86_64-unknown-linux-musl clang android-x86_64 x86_64-linux-android clang darwin-x86_64 x86_64-apple-darwin clang freebsd-x86_64 x86_64-unknown-freebsd clang
#define _LARGEFILE64_SOURCE 1
#include <stdio.h>
#ifdef _WIN32
#include <io.h>
#define LSEEK _lseeki64
#else
#include <sys/types.h>
#include <unistd.h>
#define LSEEK lseek
#endif

#ifdef _WIN32
#define z_off_t long
#else
#define z_off_t off_t
#endif

#if defined(_WIN32)
#define z_off64_t __int64
#else
#define z_off64_t z_off_t
#endif

struct cursor {
    int fd;
    z_off64_t start;
    z_off64_t pos;
};

static void open_at(struct cursor *cursor, int fd, long where) {
    cursor->fd = fd;
    cursor->pos = (z_off64_t)where;
    cursor->start = LSEEK(fd, 0, SEEK_CUR);
}

static z_off64_t position_of(int fd) {
    return LSEEK(fd, 0, SEEK_CUR);
}

int main(void) {
    struct cursor cursor = {0, 0, 10};
    open_at(&cursor, 0, 4);
    printf("%lld %d\n", (long long)cursor.pos, cursor.start >= -1);
    printf("%d\n", position_of(0) >= -1);
    return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}target android-x86_64: 1 compiles
// CHECK-NEXT:   macro_type_alias_typedef_casts.c: [] 1 compiled
// CHECK-NEXT: target darwin-x86_64: 1 compiles
// CHECK-NEXT:   macro_type_alias_typedef_casts.c: [] 1 compiled
// CHECK-NEXT: target freebsd-x86_64: 1 compiles
// CHECK-NEXT:   macro_type_alias_typedef_casts.c: [] 1 compiled
// CHECK-NEXT: target linux-x86_64: 1 compiles
// CHECK-NEXT:   macro_type_alias_typedef_casts.c: [] 1 compiled
// CHECK-NEXT: target musl-x86_64: 1 compiles
// CHECK-NEXT:   macro_type_alias_typedef_casts.c: [] 1 compiled
// CHECK-NEXT: target windows-x86_64: 1 compiles
// CHECK-NEXT:   macro_type_alias_typedef_casts.c: [] 1 compiled
// CHECK-NEXT: total: 6 compiles across 6 targets
// CHECK-NEXT: unit macro_type_alias_typedef_casts: 17 items, 10 gated, 1 duplicated functions
// CHECK-NEXT:   duplicated fn:position_of: 4 variants
// CHECK-NEXT:   spliced record:cursor: 2 variants
// CHECK-NEXT:   spliced fn:open_at: 4 variants
// CHECK-NEXT:   spliced fn:__slate_main: 2 variants
// CHECK-NEXT: macros: 0 function-like, 0 lifted at least once (expansions counted per distinct compile)
// CHECK-NEXT: projection: 12 checked, 0 not translatable, 0 mismatches
// CHECK-NEXT: signatures: 0 shared symbols, 0 mismatches
// CHECK-NEXT: exit: 0
// CHECK-NEXT: file main.rs
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(not(any(target_os = "freebsd", target_env = "gnu", windows)))]
// CHECK-NEXT: fn position_of(fd: i32) -> off_t {
// CHECK-NEXT:     unsafe { lseek(fd, (0 as off_t) as i64, slate_support::SEEK_CUR as i32) as off_t }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(target_env = "gnu")]
// CHECK-NEXT: fn position_of(fd: i32) -> off_t {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (lseek(fd, (0 as c_long) as i64, slate_support::SEEK_CUR as i32) as c_long)
// CHECK-NEXT:             as off_t
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(target_os = "freebsd")]
// CHECK-NEXT: fn position_of(fd: i32) -> off_t {
// CHECK-NEXT:     unsafe { (lseek(fd, 0i64, slate_support::SEEK_CUR as i32) as c_long) as off_t }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(unix)]
// CHECK-NEXT: type z_off64_t = off_t;
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(unix)]
// CHECK-NEXT: use slate_support::lseek;
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(windows)]
// CHECK-NEXT: fn position_of(fd: i32) -> i64 {
// CHECK-NEXT:     unsafe { _lseeki64(fd, 0i64, slate_support::SEEK_CUR as i32) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(windows)]
// CHECK-NEXT: mod __slate_oldnames {
// CHECK-NEXT:     #[link(name = "oldnames")]
// CHECK-NEXT:     unsafe extern "C" {}
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(windows)]
// CHECK-NEXT: type z_off64_t = i64;
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(windows)]
// CHECK-NEXT: unsafe extern "C" {
// CHECK-NEXT:     fn _lseeki64([[ARG_0:arg[0-9]+]]: i32, [[ARG_1:arg[0-9]+]]: i64, [[ARG_2:arg[0-9]+]]: i32) -> i64;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct cursor {
// CHECK-NEXT:     fd: i32,
// CHECK-NEXT:     start: z_off64_t,
// CHECK-NEXT:     pos: z_off64_t,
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
// CHECK-NEXT: //! merge-extra-targets: musl-x86_64 x86_64-unknown-linux-musl clang android-x86_64 x86_64-linux-android clang darwin-x86_64 x86_64-apple-darwin clang freebsd-x86_64 x86_64-unknown-freebsd clang
// CHECK-NEXT: #[cfg(not(any(all(target_arch = "x86_64", target_os = "android"), all(target_arch = "x86_64", target_os = "macos"), all(target_arch = "x86_64", target_os = "freebsd"), all(target_arch = "x86_64", target_os = "linux", target_env = "gnu"), all(target_arch = "x86_64", target_os = "linux", target_env = "musl"), all(target_arch = "x86_64", windows, target_env = "msvc"))))]
// CHECK-NEXT: compile_error!("this crate was not translated for this target");
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut cursor: cursor = {
// CHECK-NEXT:         let mut [[T_0:__t[0-9]+]]: cursor = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         [[T_0]].fd = 0i32;
// CHECK-NEXT:         [[T_0]].start = 0 as z_off64_t;
// CHECK-NEXT:         [[T_0]].pos = 10 as z_off64_t;
// CHECK-NEXT:         [[T_0]]
// CHECK-NEXT:     };
// CHECK-NEXT:     open_at(&mut cursor, 0i32, 4 as c_long);
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"%lld %d\n".as_ptr(),
// CHECK-NEXT:                 cursor.pos,
// CHECK-NEXT:                 (cursor.start >= -1) as i32,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(c"%d\n".as_ptr(), (position_of(0i32) >= -1) as i32)
// CHECK-NEXT:         };
// CHECK-NEXT:     }
// CHECK-NEXT:     #[cfg(unix)]
// CHECK-NEXT:     {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"%lld %d\n".as_ptr(),
// CHECK-NEXT:                 cursor.pos as i64,
// CHECK-NEXT:                 (cursor.start >= -1) as i32,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:     }
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     #[cfg(unix)]
// CHECK-NEXT:     {
// CHECK-NEXT:         println!("{}", (position_of(0i32) >= -1) as i32);
// CHECK-NEXT:     }
// CHECK-NEXT:     0
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn open_at(cursor: &mut cursor, fd: i32, r#where: c_long) {
// CHECK-NEXT:     (*cursor).fd = fd;
// CHECK-NEXT:     (*cursor).pos = r#where as z_off64_t;
// CHECK-NEXT:     #[cfg(not(any(target_os = "freebsd", target_env = "gnu", windows)))]
// CHECK-NEXT:     {
// CHECK-NEXT:         (*cursor).start = unsafe {
// CHECK-NEXT:             lseek(fd, (0 as off_t) as i64, slate_support::SEEK_CUR as i32) as z_off64_t
// CHECK-NEXT:         };
// CHECK-NEXT:     }
// CHECK-NEXT:     #[cfg(target_os = "freebsd")]
// CHECK-NEXT:     {
// CHECK-NEXT:         (*cursor).start = unsafe {
// CHECK-NEXT:             (lseek(fd, 0i64, slate_support::SEEK_CUR as i32) as c_long) as z_off64_t
// CHECK-NEXT:         };
// CHECK-NEXT:     }
// CHECK-NEXT:     #[cfg(target_env = "gnu")]
// CHECK-NEXT:     {
// CHECK-NEXT:         (*cursor).start = unsafe {
// CHECK-NEXT:             (lseek(fd, (0 as c_long) as i64, slate_support::SEEK_CUR as i32) as c_long)
// CHECK-NEXT:                 as z_off64_t
// CHECK-NEXT:         };
// CHECK-NEXT:     }
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     {
// CHECK-NEXT:         (*cursor).start = unsafe { _lseeki64(fd, 0i64, slate_support::SEEK_CUR as i32) };
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: use core::ffi::c_char;
// CHECK-NEXT: use core::ffi::c_long;
// CHECK-NEXT: #[cfg(unix)]
// CHECK-NEXT: use slate_support::off_t;
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
