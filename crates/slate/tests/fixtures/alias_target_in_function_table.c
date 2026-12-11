#include <stdio.h>

struct param {
    int temp;
    int id;
};

typedef int (*cb_t)(struct param *);

static int ev_create(struct param *p) {
    p->id = 1;
    return 0;
}

int ev_tz(struct param *p) {
    return p->temp;
}

int ev_tz_delete(struct param *p) __attribute__((alias("ev_tz")));

enum { EV_CREATE = 1, EV_TZ, EV_DELETE, EV_MAX };

static cb_t event_cb[EV_MAX] = {
    [EV_CREATE] = ev_create,
    [EV_TZ] = ev_tz,
    [EV_DELETE] = ev_tz_delete,
};

static int fire(int event, struct param *p) {
    return event_cb[event](p);
}

int main(void) {
    struct param p = {3, 0};
    printf("%d %d %d %d\n", fire(EV_DELETE, &p), fire(EV_CREATE, &p), fire(EV_TZ, &p), p.id);
    return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct param {
// CHECK-NEXT:     temp: i32,
// CHECK-NEXT:     id: i32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: const EV_CREATE: u32 = 1;
// CHECK-EMPTY:
// CHECK-NEXT: const EV_TZ: u32 = 2;
// CHECK-EMPTY:
// CHECK-NEXT: const EV_DELETE: u32 = 3;
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlign16<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(link_section = ".text.slate_distinct.main.ev_create")]
// CHECK-NEXT: extern "C-unwind" fn ev_create(p: *mut param) -> i32 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (*p).id = 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     0
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(link_section = ".text.slate_distinct.main.ev_tz")]
// CHECK-NEXT: extern "C-unwind" fn ev_tz(p: *mut param) -> i32 {
// CHECK-NEXT:     unsafe { (*p).temp }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static mut event_cb: __SlateAlign16<[Option<unsafe extern "C-unwind" fn(*mut param) -> i32>; 4]> = __SlateAlign16(
// CHECK-NEXT:     {
// CHECK-NEXT:         let mut [[T_0:__t[0-9]+]]: [Option<unsafe extern "C-unwind" fn(*mut param) -> i32>; 4] = unsafe {
// CHECK-NEXT:             core::mem::zeroed()
// CHECK-NEXT:         };
// CHECK-NEXT:         [[T_0]][1] = Some(ev_create);
// CHECK-NEXT:         [[T_0]][2] = Some(ev_tz);
// CHECK-NEXT:         [[T_0]][3] = Some(ev_tz);
// CHECK-NEXT:         [[T_0]]
// CHECK-NEXT:     },
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: fn fire(event: i32, p: *mut param) -> i32 {
// CHECK-NEXT:     unsafe { event_cb.0[event as usize].unwrap()(p) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut p: param = param { temp: 3, id: 0 };
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {} {} {}",
// CHECK-NEXT:         fire(EV_DELETE as i32, core::ptr::addr_of_mut!(p)),
// CHECK-NEXT:         fire(EV_CREATE as i32, core::ptr::addr_of_mut!(p)),
// CHECK-NEXT:         fire(EV_TZ as i32, core::ptr::addr_of_mut!(p)),
// CHECK-NEXT:         p.id
// CHECK-NEXT:     );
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
