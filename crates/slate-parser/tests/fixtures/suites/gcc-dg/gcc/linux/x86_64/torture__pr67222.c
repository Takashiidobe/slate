/* PR middle-end/67222 - ICE in gimple_call_arg with bogus posix_memalign */
/* { dg-do compile } */
/* { dg-additional-options "-fpermissive" } */

void
foo (void **p)
{
  posix_memalign (); /* { dg-warning "implicit declaration" } */
  posix_memalign (p);
  posix_memalign (0);
  posix_memalign (p, 1);
  posix_memalign (p, "foo");
  posix_memalign ("gnu", "gcc");
  posix_memalign (1, p);
  posix_memalign (1, 2);
  posix_memalign (1, 2, 3);
  posix_memalign (p, p, p);
  posix_memalign (p, "qui", 3);
  posix_memalign (p, 1, 2);
}

/* Prune warnings:
  { dg-prune-output "call to built-in function declared without prototype" }
  { dg-prune-output "too few arguments to built-in function" }
  { dg-prune-output "incompatible pointer type" }
  { dg-prune-output "\\\[-Wint-conversion]" }  */

// SLATE-FILECHECK-STD DEFAULT gnu23
// SLATE-FILECHECK-ARGS -fpermissive
// SLATE-FILECHECK-DEFINES DEFAULT

// SLATE-FILECHECK-BEGIN DEFAULT
// DEFAULT: module {
// DEFAULT-NEXT:     target "x86_64-unknown-linux-gnu" {
// DEFAULT-NEXT:         endian = little;
// DEFAULT-NEXT:         pointer [size=8, align=8];
// DEFAULT-NEXT:         stack_alignment = 16;
// DEFAULT-NEXT:         long_double = f80;
// DEFAULT-NEXT:         storage bool [size=1, align=1];
// DEFAULT-NEXT:         storage i8, u8 [size=1, align=1];
// DEFAULT-NEXT:         storage i16, u16 [size=2, align=2];
// DEFAULT-NEXT:         storage i32, u32 [size=4, align=4];
// DEFAULT-NEXT:         storage i64, u64 [size=8, align=8];
// DEFAULT-NEXT:         storage i128, u128 [size=16, align=16];
// DEFAULT-NEXT:         storage bf16 [size=2, align=2];
// DEFAULT-NEXT:         storage f16 [size=2, align=2];
// DEFAULT-NEXT:         storage f32 [size=4, align=4];
// DEFAULT-NEXT:         storage f64 [size=8, align=8];
// DEFAULT-NEXT:         storage f80 [size=16, align=16];
// DEFAULT-NEXT:         storage f128 [size=16, align=16];
// DEFAULT-NEXT:         storage d32 [size=4, align=4];
// DEFAULT-NEXT:         storage d64 [size=8, align=8];
// DEFAULT-NEXT:         storage d128 [size=16, align=16];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     atomic_layout = unchanged;
// DEFAULT-NEXT:     alloca [padding=8, align=16];
// DEFAULT-NEXT:     global %[[VALUE_str:[0-9]+]] .str[[VALUE_str]]: array<i8, 4> [storage=static] = code_units<array<i8, 4>>([102, 111, 111, 0]) [linkage=internal];
// DEFAULT-NEXT:     global %[[VALUE_str_2:[0-9]+]] .str[[VALUE_str_2]]: array<i8, 4> [storage=static] = code_units<array<i8, 4>>([103, 110, 117, 0]) [linkage=internal];
// DEFAULT-NEXT:     global %[[VALUE_str_3:[0-9]+]] .str[[VALUE_str_3]]: array<i8, 4> [storage=static] = code_units<array<i8, 4>>([103, 99, 99, 0]) [linkage=internal];
// DEFAULT-NEXT:     global %[[VALUE_str_4:[0-9]+]] .str[[VALUE_str_4]]: array<i8, 4> [storage=static] = code_units<array<i8, 4>>([113, 117, 105, 0]) [linkage=internal];
// DEFAULT-NEXT:     fn %[[VALUE_posix_memalign:[0-9]+]] @posix_memalign(unprototyped) -> i32 [linkage=external];
// DEFAULT-NEXT:     fn %[[VALUE_foo:[0-9]+]] @foo(%[[VALUE_p:[0-9]+]] p: ptr<ptr<void>>) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         call<i32, signature=fn(unprototyped) -> i32>(%[[VALUE_posix_memalign]]);
// DEFAULT-NEXT:         call<i32, signature=fn(unprototyped) -> i32>(%[[VALUE_posix_memalign]], read<ptr<ptr<void>>>(%[[VALUE_p]]));
// DEFAULT-NEXT:         call<i32, signature=fn(unprototyped) -> i32>(%[[VALUE_posix_memalign]], const<i32>(0));
// DEFAULT-NEXT:         call<i32, signature=fn(unprototyped) -> i32>(%[[VALUE_posix_memalign]], read<ptr<ptr<void>>>(%[[VALUE_p]]), const<i32>(1));
// DEFAULT-NEXT:         call<i32, signature=fn(unprototyped) -> i32>(%[[VALUE_posix_memalign]], read<ptr<ptr<void>>>(%[[VALUE_p]]), array_decay<ptr<i8>, length=Some(4)>(%[[VALUE_str]]));
// DEFAULT-NEXT:         call<i32, signature=fn(unprototyped) -> i32>(%[[VALUE_posix_memalign]], array_decay<ptr<i8>, length=Some(4)>(%[[VALUE_str_2]]), array_decay<ptr<i8>, length=Some(4)>(%[[VALUE_str_3]]));
// DEFAULT-NEXT:         call<i32, signature=fn(unprototyped) -> i32>(%[[VALUE_posix_memalign]], const<i32>(1), read<ptr<ptr<void>>>(%[[VALUE_p]]));
// DEFAULT-NEXT:         call<i32, signature=fn(unprototyped) -> i32>(%[[VALUE_posix_memalign]], const<i32>(1), const<i32>(2));
// DEFAULT-NEXT:         call<i32, signature=fn(ptr<ptr<void>>, u64, u64) -> i32>(%[[VALUE_posix_memalign]], int_to_ptr<ptr<ptr<void>>, reason=arg>(const<i32>(1)), reinterpret<u64, reason=arg, fits=unknown>(widen<i64, reason=arg>(const<i32>(2))) [c="__size_t"], reinterpret<u64, reason=arg, fits=unknown>(widen<i64, reason=arg>(const<i32>(3))) [c="__size_t"]);
// DEFAULT-NEXT:         call<i32, signature=fn(ptr<ptr<void>>, u64, u64) -> i32>(%[[VALUE_posix_memalign]], read<ptr<ptr<void>>>(%[[VALUE_p]]), ptr_to_int<u64, reason=arg>(read<ptr<ptr<void>>>(%[[VALUE_p]])) [c="__size_t"], ptr_to_int<u64, reason=arg>(read<ptr<ptr<void>>>(%[[VALUE_p]])) [c="__size_t"]);
// DEFAULT-NEXT:         call<i32, signature=fn(ptr<ptr<void>>, u64, u64) -> i32>(%[[VALUE_posix_memalign]], read<ptr<ptr<void>>>(%[[VALUE_p]]), ptr_to_int<u64, reason=arg>(array_decay<ptr<i8>, length=Some(4)>(%[[VALUE_str_4]])) [c="__size_t"], reinterpret<u64, reason=arg, fits=unknown>(widen<i64, reason=arg>(const<i32>(3))) [c="__size_t"]);
// DEFAULT-NEXT:         call<i32, signature=fn(ptr<ptr<void>>, u64, u64) -> i32>(%[[VALUE_posix_memalign]], read<ptr<ptr<void>>>(%[[VALUE_p]]), reinterpret<u64, reason=arg, fits=unknown>(widen<i64, reason=arg>(const<i32>(1))) [c="__size_t"], reinterpret<u64, reason=arg, fits=unknown>(widen<i64, reason=arg>(const<i32>(2))) [c="__size_t"]);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
