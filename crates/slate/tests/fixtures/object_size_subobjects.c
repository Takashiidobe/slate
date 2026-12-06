#include <stdio.h>

struct Record {
  int  head;
  char name[10];
  int  tail;
};

struct Trailing {
  int count;
  int items[2];
};

struct Nested {
  struct Record record;
  int           extra[3];
};

static struct Record global_record;

#define SIZES(...)                                                             \
  printf("%-22s %lu %lu %lu %lu\n", #__VA_ARGS__,                              \
         (unsigned long)__builtin_object_size(__VA_ARGS__, 0),                 \
         (unsigned long)__builtin_object_size(__VA_ARGS__, 1),                 \
         (unsigned long)__builtin_object_size(__VA_ARGS__, 2),                 \
         (unsigned long)__builtin_object_size(__VA_ARGS__, 3))

static unsigned long member_sizes(struct Record *record, struct Trailing *trailing) {
  return __builtin_object_size(&record->name, 1) * 1000 +
         __builtin_object_size(record->name + 4, 3) * 100 +
         __builtin_object_size(trailing->items, 3);
}

int main(void) {
  struct Record   record;
  struct Trailing trailing;
  struct Nested   nested;
  int             numbers[5];
  int             index = 2;

  SIZES(&record);
  SIZES(&record.name);
  SIZES(&record.name[3]);
  SIZES(record.name + 12);
  SIZES(&record.tail);
  SIZES((char *)&record.head);
  SIZES((char *)&record.head + 1);
  SIZES((char *)&record.head + 2);
  SIZES((void *)&record.head);
  SIZES(trailing.items);
  SIZES(&trailing.items[1]);
  SIZES(&nested.record.name[1]);
  SIZES(nested.extra + 1);
  SIZES(&nested.record);
  SIZES(numbers);
  SIZES(&numbers[5]);
  SIZES(&numbers[7]);
  SIZES(numbers - 1);
  SIZES(&numbers);
  SIZES(&numbers + 1);
  SIZES("hello");
  SIZES(&"hello"[2]);
  SIZES(((int[]){1, 2, 3}));
  SIZES(&global_record.name[2]);

  printf("members %lu\n", member_sizes(&record, &trailing));
  printf("effects %lu %lu %lu %d\n",
         (unsigned long)__builtin_object_size(&numbers[index++], 0),
         (unsigned long)__builtin_object_size(&numbers[index++], 2),
         (unsigned long)__builtin_dynamic_object_size(&numbers[index++], 1),
         index);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SIZES {
// CHECK-NEXT:     () => {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"%-22s %lu %lu %lu %lu\n".as_ptr(),
// CHECK-NEXT:                 c"&record.name[3]".as_ptr() as *mut i8,
// CHECK-NEXT:                 13u64,
// CHECK-NEXT:                 7u64,
// CHECK-NEXT:                 13u64,
// CHECK-NEXT:                 7u64,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SIZES__2 {
// CHECK-NEXT:     () => {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"%-22s %lu %lu %lu %lu\n".as_ptr(),
// CHECK-NEXT:                 c"&record.tail".as_ptr() as *mut i8,
// CHECK-NEXT:                 4u64,
// CHECK-NEXT:                 4u64,
// CHECK-NEXT:                 4u64,
// CHECK-NEXT:                 4u64,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SIZES__3 {
// CHECK-NEXT:     () => {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"%-22s %lu %lu %lu %lu\n".as_ptr(),
// CHECK-NEXT:                 c"&\"hello\"[2]".as_ptr() as *mut i8,
// CHECK-NEXT:                 4u64,
// CHECK-NEXT:                 4u64,
// CHECK-NEXT:                 4u64,
// CHECK-NEXT:                 4u64,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SIZES__4 {
// CHECK-NEXT:     () => {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"%-22s %lu %lu %lu %lu\n".as_ptr(),
// CHECK-NEXT:                 c"&nested.record.name[1]".as_ptr() as *mut i8,
// CHECK-NEXT:                 27u64,
// CHECK-NEXT:                 9u64,
// CHECK-NEXT:                 27u64,
// CHECK-NEXT:                 9u64,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SIZES__5 {
// CHECK-NEXT:     () => {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"%-22s %lu %lu %lu %lu\n".as_ptr(),
// CHECK-NEXT:                 c"numbers".as_ptr() as *mut i8,
// CHECK-NEXT:                 20u64,
// CHECK-NEXT:                 20u64,
// CHECK-NEXT:                 20u64,
// CHECK-NEXT:                 20u64,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SIZES__6 {
// CHECK-NEXT:     () => {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"%-22s %lu %lu %lu %lu\n".as_ptr(),
// CHECK-NEXT:                 c"numbers - 1".as_ptr() as *mut i8,
// CHECK-NEXT:                 0u64,
// CHECK-NEXT:                 0u64,
// CHECK-NEXT:                 0u64,
// CHECK-NEXT:                 0u64,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SIZES__7 {
// CHECK-NEXT:     () => {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"%-22s %lu %lu %lu %lu\n".as_ptr(),
// CHECK-NEXT:                 c"&numbers[5]".as_ptr() as *mut i8,
// CHECK-NEXT:                 0u64,
// CHECK-NEXT:                 0u64,
// CHECK-NEXT:                 0u64,
// CHECK-NEXT:                 0u64,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SIZES__8 {
// CHECK-NEXT:     () => {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"%-22s %lu %lu %lu %lu\n".as_ptr(),
// CHECK-NEXT:                 c"(char *)&record.head".as_ptr() as *mut i8,
// CHECK-NEXT:                 20u64,
// CHECK-NEXT:                 4u64,
// CHECK-NEXT:                 20u64,
// CHECK-NEXT:                 4u64,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SIZES__9 {
// CHECK-NEXT:     () => {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"%-22s %lu %lu %lu %lu\n".as_ptr(),
// CHECK-NEXT:                 c"nested.extra + 1".as_ptr() as *mut i8,
// CHECK-NEXT:                 8u64,
// CHECK-NEXT:                 8u64,
// CHECK-NEXT:                 8u64,
// CHECK-NEXT:                 8u64,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SIZES__10 {
// CHECK-NEXT:     () => {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"%-22s %lu %lu %lu %lu\n".as_ptr(),
// CHECK-NEXT:                 c"(char *)&record.head + 2".as_ptr() as *mut i8,
// CHECK-NEXT:                 18u64,
// CHECK-NEXT:                 18u64,
// CHECK-NEXT:                 18u64,
// CHECK-NEXT:                 0u64,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SIZES__11 {
// CHECK-NEXT:     () => {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"%-22s %lu %lu %lu %lu\n".as_ptr(),
// CHECK-NEXT:                 c"((int[]){1, 2, 3})".as_ptr() as *mut i8,
// CHECK-NEXT:                 12u64,
// CHECK-NEXT:                 12u64,
// CHECK-NEXT:                 12u64,
// CHECK-NEXT:                 12u64,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SIZES__12 {
// CHECK-NEXT:     () => {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"%-22s %lu %lu %lu %lu\n".as_ptr(),
// CHECK-NEXT:                 c"&numbers".as_ptr() as *mut i8,
// CHECK-NEXT:                 20u64,
// CHECK-NEXT:                 20u64,
// CHECK-NEXT:                 20u64,
// CHECK-NEXT:                 20u64,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SIZES__13 {
// CHECK-NEXT:     () => {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"%-22s %lu %lu %lu %lu\n".as_ptr(),
// CHECK-NEXT:                 c"&global_record.name[2]".as_ptr() as *mut i8,
// CHECK-NEXT:                 14u64,
// CHECK-NEXT:                 8u64,
// CHECK-NEXT:                 14u64,
// CHECK-NEXT:                 8u64,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SIZES__14 {
// CHECK-NEXT:     () => {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"%-22s %lu %lu %lu %lu\n".as_ptr(),
// CHECK-NEXT:                 c"&nested.record".as_ptr() as *mut i8,
// CHECK-NEXT:                 32u64,
// CHECK-NEXT:                 20u64,
// CHECK-NEXT:                 32u64,
// CHECK-NEXT:                 20u64,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SIZES__15 {
// CHECK-NEXT:     () => {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"%-22s %lu %lu %lu %lu\n".as_ptr(),
// CHECK-NEXT:                 c"&record".as_ptr() as *mut i8,
// CHECK-NEXT:                 20u64,
// CHECK-NEXT:                 20u64,
// CHECK-NEXT:                 20u64,
// CHECK-NEXT:                 20u64,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SIZES__16 {
// CHECK-NEXT:     () => {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"%-22s %lu %lu %lu %lu\n".as_ptr(),
// CHECK-NEXT:                 c"(void *)&record.head".as_ptr() as *mut i8,
// CHECK-NEXT:                 20u64,
// CHECK-NEXT:                 4u64,
// CHECK-NEXT:                 20u64,
// CHECK-NEXT:                 4u64,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SIZES__17 {
// CHECK-NEXT:     () => {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"%-22s %lu %lu %lu %lu\n".as_ptr(),
// CHECK-NEXT:                 c"&record.name".as_ptr() as *mut i8,
// CHECK-NEXT:                 16u64,
// CHECK-NEXT:                 10u64,
// CHECK-NEXT:                 16u64,
// CHECK-NEXT:                 10u64,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SIZES__18 {
// CHECK-NEXT:     () => {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"%-22s %lu %lu %lu %lu\n".as_ptr(),
// CHECK-NEXT:                 c"&numbers[7]".as_ptr() as *mut i8,
// CHECK-NEXT:                 0u64,
// CHECK-NEXT:                 0u64,
// CHECK-NEXT:                 0u64,
// CHECK-NEXT:                 0u64,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SIZES__19 {
// CHECK-NEXT:     () => {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"%-22s %lu %lu %lu %lu\n".as_ptr(),
// CHECK-NEXT:                 c"&numbers + 1".as_ptr() as *mut i8,
// CHECK-NEXT:                 0u64,
// CHECK-NEXT:                 0u64,
// CHECK-NEXT:                 0u64,
// CHECK-NEXT:                 0u64,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SIZES__20 {
// CHECK-NEXT:     () => {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"%-22s %lu %lu %lu %lu\n".as_ptr(),
// CHECK-NEXT:                 c"record.name + 12".as_ptr() as *mut i8,
// CHECK-NEXT:                 4u64,
// CHECK-NEXT:                 4u64,
// CHECK-NEXT:                 4u64,
// CHECK-NEXT:                 0u64,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SIZES__21 {
// CHECK-NEXT:     () => {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"%-22s %lu %lu %lu %lu\n".as_ptr(),
// CHECK-NEXT:                 c"trailing.items".as_ptr() as *mut i8,
// CHECK-NEXT:                 8u64,
// CHECK-NEXT:                 8u64,
// CHECK-NEXT:                 8u64,
// CHECK-NEXT:                 8u64,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SIZES__22 {
// CHECK-NEXT:     () => {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"%-22s %lu %lu %lu %lu\n".as_ptr(),
// CHECK-NEXT:                 c"&trailing.items[1]".as_ptr() as *mut i8,
// CHECK-NEXT:                 4u64,
// CHECK-NEXT:                 4u64,
// CHECK-NEXT:                 4u64,
// CHECK-NEXT:                 4u64,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SIZES__23 {
// CHECK-NEXT:     () => {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"%-22s %lu %lu %lu %lu\n".as_ptr(),
// CHECK-NEXT:                 c"\"hello\"".as_ptr() as *mut i8,
// CHECK-NEXT:                 6u64,
// CHECK-NEXT:                 6u64,
// CHECK-NEXT:                 6u64,
// CHECK-NEXT:                 6u64,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SIZES__24 {
// CHECK-NEXT:     () => {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"%-22s %lu %lu %lu %lu\n".as_ptr(),
// CHECK-NEXT:                 c"(char *)&record.head + 1".as_ptr() as *mut i8,
// CHECK-NEXT:                 19u64,
// CHECK-NEXT:                 19u64,
// CHECK-NEXT:                 19u64,
// CHECK-NEXT:                 0u64,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct Record {
// CHECK-NEXT:     head: i32,
// CHECK-NEXT:     name: [i8; 10],
// CHECK-NEXT:     tail: i32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl Record {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         head: 0i32,
// CHECK-NEXT:         name: [0i8; 10],
// CHECK-NEXT:         tail: 0i32,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct Trailing {
// CHECK-NEXT:     count: i32,
// CHECK-NEXT:     items: [i32; 2],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl Trailing {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         count: 0i32,
// CHECK-NEXT:         items: [0i32; 2],
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct Nested {
// CHECK-NEXT:     record: Record,
// CHECK-NEXT:     extra: [i32; 3],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl Nested {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         record: Record::ZERO,
// CHECK-NEXT:         extra: [0i32; 3],
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlign16<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: static mut global_record: Record = unsafe { core::mem::zeroed() };
// CHECK-EMPTY:
// CHECK-NEXT: fn member_sizes(record: &Record, trailing: &Trailing) -> u64 {
// CHECK-NEXT:     10u64.wrapping_mul(1000u64).wrapping_add(6u64.wrapping_mul(100u64)).wrapping_add(8)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let record: Record = Record::ZERO;
// CHECK-NEXT:     let trailing: Trailing = Trailing::ZERO;
// CHECK-NEXT:     let nested: Nested = Nested::ZERO;
// CHECK-NEXT:     let numbers: __SlateAlign16<[i32; 5]> = __SlateAlign16([0i32; 5]);
// CHECK-NEXT:     let index: i32 = 2;
// CHECK-NEXT:     SIZES__15!();
// CHECK-NEXT:     SIZES__17!();
// CHECK-NEXT:     SIZES!();
// CHECK-NEXT:     SIZES__20!();
// CHECK-NEXT:     SIZES__2!();
// CHECK-NEXT:     SIZES__8!();
// CHECK-NEXT:     SIZES__24!();
// CHECK-NEXT:     SIZES__10!();
// CHECK-NEXT:     SIZES__16!();
// CHECK-NEXT:     SIZES__21!();
// CHECK-NEXT:     SIZES__22!();
// CHECK-NEXT:     SIZES__4!();
// CHECK-NEXT:     SIZES__9!();
// CHECK-NEXT:     SIZES__14!();
// CHECK-NEXT:     SIZES__5!();
// CHECK-NEXT:     SIZES__7!();
// CHECK-NEXT:     SIZES__18!();
// CHECK-NEXT:     SIZES__6!();
// CHECK-NEXT:     SIZES__12!();
// CHECK-NEXT:     SIZES__19!();
// CHECK-NEXT:     SIZES__23!();
// CHECK-NEXT:     SIZES__3!();
// CHECK-NEXT:     SIZES__11!();
// CHECK-NEXT:     SIZES__13!();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"members %lu\n".as_ptr(),
// CHECK-NEXT:             member_sizes(&record, &trailing),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"effects %lu %lu %lu %d\n".as_ptr(),
// CHECK-NEXT:             18446744073709551615u64,
// CHECK-NEXT:             0u64,
// CHECK-NEXT:             18446744073709551615u64,
// CHECK-NEXT:             index,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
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
