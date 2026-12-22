#include <stdio.h>
#include <mach/mach_time.h>

uint64_t clock_ticks(void) { return mach_absolute_time(); }
uint64_t continuous_ticks(void) { return mach_continuous_time(); }
int clock_wait(uint64_t deadline) { return mach_wait_until(deadline); }
int clock_scale(mach_timebase_info_t info) { return mach_timebase_info(info); }
unsigned int clock_numerator(mach_timebase_info_data_t *info) { return info->numer; }
unsigned int clock_denominator(struct mach_timebase_info *info) { return info->denom; }

int main(void) {
  mach_timebase_info_data_t info = {0};
  uint64_t start = clock_ticks();
  uint64_t continuous = continuous_ticks();
  if (clock_scale(&info) || clock_wait(start))
    return 1;
  printf("%d %d %d %d\n", clock_ticks() >= start, continuous_ticks() >= continuous,
         clock_numerator(&info) != 0, clock_denominator(&info) != 0);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-apple-darwin aarch64-apple-darwin
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: use slate_support::mach::mach_time::mach_timebase_info;
// CHECK-NEXT: use slate_support::mach::mach_time::mach_wait_until;
// CHECK-NEXT: use slate_support::mach::mach_time::mach_absolute_time;
// CHECK-NEXT: use slate_support::mach::mach_time::mach_continuous_time;
// CHECK-EMPTY:
// CHECK-NEXT: fn clock_ticks() -> u64 {
// CHECK-NEXT:     unsafe { mach_absolute_time() as u64 }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn continuous_ticks() -> u64 {
// CHECK-NEXT:     unsafe { mach_continuous_time() as u64 }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn clock_wait(deadline: u64) -> i32 {
// CHECK-NEXT:     unsafe { mach_wait_until(deadline) as i32 }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn clock_scale(info: *mut slate_support::mach::mach_time::mach_timebase_info) -> i32 {
// CHECK-NEXT:     unsafe { mach_timebase_info(info) as i32 }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn clock_numerator(
// CHECK-NEXT:     info: *mut slate_support::mach::mach_time::mach_timebase_info,
// CHECK-NEXT: ) -> u32 {
// CHECK-NEXT:     unsafe { (*info).numer }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn clock_denominator(
// CHECK-NEXT:     info: *mut slate_support::mach::mach_time::mach_timebase_info,
// CHECK-NEXT: ) -> u32 {
// CHECK-NEXT:     unsafe { (*info).denom }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut info: slate_support::mach::mach_time::mach_timebase_info = {
// CHECK-NEXT:         let mut [[T_0:__t[0-9]+]]: slate_support::mach::mach_time::mach_timebase_info = unsafe {
// CHECK-NEXT:             core::mem::zeroed()
// CHECK-NEXT:         };
// CHECK-NEXT:         [[T_0]].numer = 0u32;
// CHECK-NEXT:         [[T_0]]
// CHECK-NEXT:     };
// CHECK-NEXT:     let start: u64 = clock_ticks();
// CHECK-NEXT:     let continuous: u64 = continuous_ticks();
// CHECK-NEXT:     if clock_scale(core::ptr::addr_of_mut!(info)) != 0 || clock_wait(start) != 0 {
// CHECK-NEXT:         return 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {} {} {}",
// CHECK-NEXT:         (clock_ticks() >= start) as i32,
// CHECK-NEXT:         (continuous_ticks() >= continuous) as i32,
// CHECK-NEXT:         (clock_numerator(core::ptr::addr_of_mut!(info)) != 0) as i32,
// CHECK-NEXT:         (clock_denominator(core::ptr::addr_of_mut!(info)) != 0) as i32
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
