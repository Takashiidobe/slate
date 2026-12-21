int x;
long long y;
char ch;
unsigned long z;
int g1 = 1 << 40;

int evaluated(int p) {
  int a = x << 32;
  int b = x >> -2;
  x <<= 32;
  y = y << 63;
  y = y << 64;
  int c = ch << 31;
  int d = ch << 32;
  int e = x << (1ull << 32);
  int k = p ? x << 48 : 0;
  int n = p && (x << 50);
  unsigned long j = z << 32;
  return a + b + c + d + e + k + n + (int)j;
}

int unevaluated(void) {
  int a = sizeof(x << 40);
  int b = 0;
  int c = _Alignof(char[sizeof(x << 45)]);
  int d = 0 ? x << 40 : 0;
  int e = 1 ? 0 : x << 49;
  int f = 0 && (x << 41);
  int g = 1 || (x << 42);
  int h = _Generic(0, long: x << 43, default: 0);
  return a + b + c + d + e + f + g + h;
}

int unreachable(void) {
  if (0)
    x = x << 46;
  while (0)
    x = x << 47;
  return 0;
  x = x << 51;
}

// SLATE-FILECHECK-DEFINES DEFAULT
// SLATE-FILECHECK-WARNING DEFAULT
// SLATE-FILECHECK-ARGS /std:c17

// SLATE-FILECHECK-BEGIN DEFAULT
// DEFAULT: -Wshift-count-overflow
// DEFAULT:   ⚠ '<<': shift count negative or too big, undefined behavior
// DEFAULT:    ╭─[tests/fixtures/msvc/windows/x86_64/shift_count_warnings.c:5:10]
// DEFAULT:  4 │ unsigned long z;
// DEFAULT:  5 │ int g1 = 1 << 40;
// DEFAULT:    ·          ───────
// DEFAULT:  6 │
// DEFAULT:    ╰────
// DEFAULT: -Wshift-count-overflow
// DEFAULT:   ⚠ '<<': shift count negative or too big, undefined behavior
// DEFAULT:    ╭─[tests/fixtures/msvc/windows/x86_64/shift_count_warnings.c:8:11]
// DEFAULT:  7 │ int evaluated(int p) {
// DEFAULT:  8 │   int a = x << 32;
// DEFAULT:    ·           ───────
// DEFAULT:  9 │   int b = x >> -2;
// DEFAULT:    ╰────
// DEFAULT: -Wshift-count-negative
// DEFAULT:   ⚠ '>>': shift count negative or too big, undefined behavior
// DEFAULT:     ╭─[tests/fixtures/msvc/windows/x86_64/shift_count_warnings.c:9:11]
// DEFAULT:   8 │   int a = x << 32;
// DEFAULT:   9 │   int b = x >> -2;
// DEFAULT:     ·           ───────
// DEFAULT:  10 │   x <<= 32;
// DEFAULT:     ╰────
// DEFAULT: -Wshift-count-overflow
// DEFAULT:   ⚠ '<<': shift count negative or too big, undefined behavior
// DEFAULT:     ╭─[tests/fixtures/msvc/windows/x86_64/shift_count_warnings.c:12:7]
// DEFAULT:  11 │   y = y << 63;
// DEFAULT:  12 │   y = y << 64;
// DEFAULT:     ·       ───────
// DEFAULT:  13 │   int c = ch << 31;
// DEFAULT:     ╰────
// DEFAULT: -Wshift-count-overflow
// DEFAULT:   ⚠ '<<': shift count negative or too big, undefined behavior
// DEFAULT:     ╭─[tests/fixtures/msvc/windows/x86_64/shift_count_warnings.c:14:11]
// DEFAULT:  13 │   int c = ch << 31;
// DEFAULT:  14 │   int d = ch << 32;
// DEFAULT:     ·           ────────
// DEFAULT:  15 │   int e = x << (1ull << 32);
// DEFAULT:     ╰────
// DEFAULT: -Wshift-count-overflow
// DEFAULT:   ⚠ '<<': shift count negative or too big, undefined behavior
// DEFAULT:     ╭─[tests/fixtures/msvc/windows/x86_64/shift_count_warnings.c:15:11]
// DEFAULT:  14 │   int d = ch << 32;
// DEFAULT:  15 │   int e = x << (1ull << 32);
// DEFAULT:     ·           ─────────────────
// DEFAULT:  16 │   int k = p ? x << 48 : 0;
// DEFAULT:     ╰────
// DEFAULT: -Wshift-count-overflow
// DEFAULT:   ⚠ '<<': shift count negative or too big, undefined behavior
// DEFAULT:     ╭─[tests/fixtures/msvc/windows/x86_64/shift_count_warnings.c:16:15]
// DEFAULT:  15 │   int e = x << (1ull << 32);
// DEFAULT:  16 │   int k = p ? x << 48 : 0;
// DEFAULT:     ·               ───────
// DEFAULT:  17 │   int n = p && (x << 50);
// DEFAULT:     ╰────
// DEFAULT: -Wshift-count-overflow
// DEFAULT:   ⚠ '<<': shift count negative or too big, undefined behavior
// DEFAULT:     ╭─[tests/fixtures/msvc/windows/x86_64/shift_count_warnings.c:17:17]
// DEFAULT:  16 │   int k = p ? x << 48 : 0;
// DEFAULT:  17 │   int n = p && (x << 50);
// DEFAULT:     ·                 ───────
// DEFAULT:  18 │   unsigned long j = z << 32;
// DEFAULT:     ╰────
// DEFAULT: -Wshift-count-overflow
// DEFAULT:   ⚠ '<<': shift count negative or too big, undefined behavior
// DEFAULT:     ╭─[tests/fixtures/msvc/windows/x86_64/shift_count_warnings.c:18:21]
// DEFAULT:  17 │   int n = p && (x << 50);
// DEFAULT:  18 │   unsigned long j = z << 32;
// DEFAULT:     ·                     ───────
// DEFAULT:  19 │   return a + b + c + d + e + k + n + (int)j;
// DEFAULT:     ╰────
// DEFAULT: -Wshift-count-overflow
// DEFAULT:   ⚠ '<<': shift count negative or too big, undefined behavior
// DEFAULT:     ╭─[tests/fixtures/msvc/windows/x86_64/shift_count_warnings.c:26:15]
// DEFAULT:  25 │   int c = _Alignof(char[sizeof(x << 45)]);
// DEFAULT:  26 │   int d = 0 ? x << 40 : 0;
// DEFAULT:     ·               ───────
// DEFAULT:  27 │   int e = 1 ? 0 : x << 49;
// DEFAULT:     ╰────
// DEFAULT: -Wshift-count-overflow
// DEFAULT:   ⚠ '<<': shift count negative or too big, undefined behavior
// DEFAULT:     ╭─[tests/fixtures/msvc/windows/x86_64/shift_count_warnings.c:27:19]
// DEFAULT:  26 │   int d = 0 ? x << 40 : 0;
// DEFAULT:  27 │   int e = 1 ? 0 : x << 49;
// DEFAULT:     ·                   ───────
// DEFAULT:  28 │   int f = 0 && (x << 41);
// DEFAULT:     ╰────
// DEFAULT: -Wshift-count-overflow
// DEFAULT:   ⚠ '<<': shift count negative or too big, undefined behavior
// DEFAULT:     ╭─[tests/fixtures/msvc/windows/x86_64/shift_count_warnings.c:28:17]
// DEFAULT:  27 │   int e = 1 ? 0 : x << 49;
// DEFAULT:  28 │   int f = 0 && (x << 41);
// DEFAULT:     ·                 ───────
// DEFAULT:  29 │   int g = 1 || (x << 42);
// DEFAULT:     ╰────
// DEFAULT: -Wshift-count-overflow
// DEFAULT:   ⚠ '<<': shift count negative or too big, undefined behavior
// DEFAULT:     ╭─[tests/fixtures/msvc/windows/x86_64/shift_count_warnings.c:29:17]
// DEFAULT:  28 │   int f = 0 && (x << 41);
// DEFAULT:  29 │   int g = 1 || (x << 42);
// DEFAULT:     ·                 ───────
// DEFAULT:  30 │   int h = _Generic(0, long: x << 43, default: 0);
// DEFAULT:     ╰────
// DEFAULT: -Wshift-count-overflow
// DEFAULT:   ⚠ '<<': shift count negative or too big, undefined behavior
// DEFAULT:     ╭─[tests/fixtures/msvc/windows/x86_64/shift_count_warnings.c:30:29]
// DEFAULT:  29 │   int g = 1 || (x << 42);
// DEFAULT:  30 │   int h = _Generic(0, long: x << 43, default: 0);
// DEFAULT:     ·                             ───────
// DEFAULT:  31 │   return a + b + c + d + e + f + g + h;
// DEFAULT:     ╰────
// DEFAULT: -Wshift-count-overflow
// DEFAULT:   ⚠ '<<': shift count negative or too big, undefined behavior
// DEFAULT:     ╭─[tests/fixtures/msvc/windows/x86_64/shift_count_warnings.c:36:9]
// DEFAULT:  35 │   if (0)
// DEFAULT:  36 │     x = x << 46;
// DEFAULT:     ·         ───────
// DEFAULT:  37 │   while (0)
// DEFAULT:     ╰────
// DEFAULT: -Wshift-count-overflow
// DEFAULT:   ⚠ '<<': shift count negative or too big, undefined behavior
// DEFAULT:     ╭─[tests/fixtures/msvc/windows/x86_64/shift_count_warnings.c:38:9]
// DEFAULT:  37 │   while (0)
// DEFAULT:  38 │     x = x << 47;
// DEFAULT:     ·         ───────
// DEFAULT:  39 │   return 0;
// DEFAULT:     ╰────
// DEFAULT: -Wshift-count-overflow
// DEFAULT:   ⚠ '<<': shift count negative or too big, undefined behavior
// DEFAULT:     ╭─[tests/fixtures/msvc/windows/x86_64/shift_count_warnings.c:40:7]
// DEFAULT:  39 │   return 0;
// DEFAULT:  40 │   x = x << 51;
// DEFAULT:     ·       ───────
// DEFAULT:  41 │ }
// DEFAULT:     ╰────
// SLATE-FILECHECK-END DEFAULT
// SLATE-FILECHECK-BEGIN IR-DEFAULT
// IR-DEFAULT: module {
// IR-DEFAULT-NEXT:     target "x86_64-pc-windows-msvc" {
// IR-DEFAULT-NEXT:         endian = little;
// IR-DEFAULT-NEXT:         pointer [size=8, align=8];
// IR-DEFAULT-NEXT:         stack_alignment = 16;
// IR-DEFAULT-NEXT:         long_double = f64;
// IR-DEFAULT-NEXT:         storage bool [size=1, align=1];
// IR-DEFAULT-NEXT:         storage i8, u8 [size=1, align=1];
// IR-DEFAULT-NEXT:         storage i16, u16 [size=2, align=2];
// IR-DEFAULT-NEXT:         storage i32, u32 [size=4, align=4];
// IR-DEFAULT-NEXT:         storage i64, u64 [size=8, align=8];
// IR-DEFAULT-NEXT:         storage i128, u128 [size=16, align=16];
// IR-DEFAULT-NEXT:         storage bf16 [size=2, align=2];
// IR-DEFAULT-NEXT:         storage f16 [size=2, align=2];
// IR-DEFAULT-NEXT:         storage f32 [size=4, align=4];
// IR-DEFAULT-NEXT:         storage f64 [size=8, align=8];
// IR-DEFAULT-NEXT:         storage f128 [size=16, align=16];
// IR-DEFAULT-NEXT:         storage d32 [size=4, align=4];
// IR-DEFAULT-NEXT:         storage d64 [size=8, align=8];
// IR-DEFAULT-NEXT:         storage d128 [size=16, align=16];
// IR-DEFAULT-NEXT:     }
// IR-DEFAULT-NEXT:     atomic_layout = lock_prefix;
// IR-DEFAULT-NEXT:     global %[[VALUE_x:[0-9]+]] x: i32 [storage=static] [linkage=external];
// IR-DEFAULT-NEXT:     global %[[VALUE_y:[0-9]+]] y: i64 [storage=static] [linkage=external];
// IR-DEFAULT-NEXT:     global %[[VALUE_ch:[0-9]+]] ch: i8 [storage=static] [linkage=external];
// IR-DEFAULT-NEXT:     global %[[VALUE_z:[0-9]+]] z: u32 [storage=static] [linkage=external];
// IR-DEFAULT-NEXT:     global %[[VALUE_g1:[0-9]+]] g1: i32 [storage=static] = shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(const<i32>(1), const<i32>(40)) [linkage=external];
// IR-DEFAULT-NEXT:     fn %[[VALUE_evaluated:[0-9]+]] @evaluated(%[[VALUE_p:[0-9]+]] p: i32) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-DEFAULT-NEXT:         let %[[VALUE_a:[0-9]+]] a: i32 [storage=automatic] = shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(read<i32>(%[[VALUE_x]]), const<i32>(32));
// IR-DEFAULT-NEXT:         let %[[VALUE_b:[0-9]+]] b: i32 [storage=automatic] = shr<i32, amount_out_of_range=ub, fill=sign_extend>(read<i32>(%[[VALUE_x]]), neg<i32, overflow=ub>(const<i32>(2)));
// IR-DEFAULT-NEXT:         update<i32, result=new>(%[[VALUE_x]], shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(old<i32>, const<i32>(32)));
// IR-DEFAULT-NEXT:         write<i64>(%[[VALUE_y]], shl<i64, overflow=ub, amount_out_of_range=ub, negative_left=ub>(read<i64>(%[[VALUE_y]]), const<i32>(63)));
// IR-DEFAULT-NEXT:         write<i64>(%[[VALUE_y]], shl<i64, overflow=ub, amount_out_of_range=ub, negative_left=ub>(read<i64>(%[[VALUE_y]]), const<i32>(64)));
// IR-DEFAULT-NEXT:         let %[[VALUE_c:[0-9]+]] c: i32 [storage=automatic] = shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(widen<i32, reason=promotion>(read<i8>(%[[VALUE_ch]])), const<i32>(31));
// IR-DEFAULT-NEXT:         let %[[VALUE_d:[0-9]+]] d: i32 [storage=automatic] = shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(widen<i32, reason=promotion>(read<i8>(%[[VALUE_ch]])), const<i32>(32));
// IR-DEFAULT-NEXT:         let %[[VALUE_e:[0-9]+]] e: i32 [storage=automatic] = shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(read<i32>(%[[VALUE_x]]), shl<u64, overflow=wrap, amount_out_of_range=ub>(const<u64>(1), const<i32>(32)));
// IR-DEFAULT-NEXT:         let %[[VALUE_k:[0-9]+]] k: i32 [storage=automatic] = conditional<i32>(ne<i32>(read<i32>(%[[VALUE_p]]), const<i32>(0)), shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(read<i32>(%[[VALUE_x]]), const<i32>(48)), const<i32>(0));
// IR-DEFAULT-NEXT:         let %[[VALUE_n:[0-9]+]] n: i32 [storage=automatic] = from_bool<i32, reason=assign>(logical_and<bool>(ne<i32>(read<i32>(%[[VALUE_p]]), const<i32>(0)), ne<i32>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(read<i32>(%[[VALUE_x]]), const<i32>(50)), const<i32>(0))));
// IR-DEFAULT-NEXT:         let %[[VALUE_j:[0-9]+]] j: u32 [storage=automatic] = shl<u32, overflow=wrap, amount_out_of_range=ub>(read<u32>(%[[VALUE_z]]), const<i32>(32));
// IR-DEFAULT-NEXT:         return add<i32, overflow=ub>(add<i32, overflow=ub>(add<i32, overflow=ub>(add<i32, overflow=ub>(add<i32, overflow=ub>(add<i32, overflow=ub>(add<i32, overflow=ub>(read<i32>(%[[VALUE_a]]), read<i32>(%[[VALUE_b]])), read<i32>(%[[VALUE_c]])), read<i32>(%[[VALUE_d]])), read<i32>(%[[VALUE_e]])), read<i32>(%[[VALUE_k]])), read<i32>(%[[VALUE_n]])), reinterpret<i32, reason=explicit, fits=unknown>(read<u32>(%[[VALUE_j]])));
// IR-DEFAULT-NEXT:     }
// IR-DEFAULT-NEXT:     fn %[[VALUE_unevaluated:[0-9]+]] @unevaluated() -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-DEFAULT-NEXT:         let %[[VALUE_a_2:[0-9]+]] a: i32 [storage=automatic] = reinterpret<i32, reason=assign, fits=unknown>(truncate<u32, reason=assign, fits=always>(size_of<u64, i32>(4) [c="__size_t"]));
// IR-DEFAULT-NEXT:         let %[[VALUE_b_2:[0-9]+]] b: i32 [storage=automatic] = const<i32>(0);
// IR-DEFAULT-NEXT:         let %[[VALUE_c_2:[0-9]+]] c: i32 [storage=automatic] = reinterpret<i32, reason=assign, fits=unknown>(truncate<u32, reason=assign, fits=always>(align_of<u64, array<i8, 4>>(1) [c="__size_t"]));
// IR-DEFAULT-NEXT:         let %[[VALUE_d_2:[0-9]+]] d: i32 [storage=automatic] = conditional<i32>(ne<i32>(const<i32>(0), const<i32>(0)), shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(read<i32>(%[[VALUE_x]]), const<i32>(40)), const<i32>(0));
// IR-DEFAULT-NEXT:         let %[[VALUE_e_2:[0-9]+]] e: i32 [storage=automatic] = conditional<i32>(ne<i32>(const<i32>(1), const<i32>(0)), const<i32>(0), shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(read<i32>(%[[VALUE_x]]), const<i32>(49)));
// IR-DEFAULT-NEXT:         let %[[VALUE_f:[0-9]+]] f: i32 [storage=automatic] = from_bool<i32, reason=assign>(logical_and<bool>(ne<i32>(const<i32>(0), const<i32>(0)), ne<i32>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(read<i32>(%[[VALUE_x]]), const<i32>(41)), const<i32>(0))));
// IR-DEFAULT-NEXT:         let %[[VALUE_g:[0-9]+]] g: i32 [storage=automatic] = from_bool<i32, reason=assign>(logical_or<bool>(ne<i32>(const<i32>(1), const<i32>(0)), ne<i32>(shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(read<i32>(%[[VALUE_x]]), const<i32>(42)), const<i32>(0))));
// IR-DEFAULT-NEXT:         let %[[VALUE_h:[0-9]+]] h: i32 [storage=automatic] = const<i32>(0);
// IR-DEFAULT-NEXT:         return add<i32, overflow=ub>(add<i32, overflow=ub>(add<i32, overflow=ub>(add<i32, overflow=ub>(add<i32, overflow=ub>(add<i32, overflow=ub>(add<i32, overflow=ub>(read<i32>(%[[VALUE_a_2]]), read<i32>(%[[VALUE_b_2]])), read<i32>(%[[VALUE_c_2]])), read<i32>(%[[VALUE_d_2]])), read<i32>(%[[VALUE_e_2]])), read<i32>(%[[VALUE_f]])), read<i32>(%[[VALUE_g]])), read<i32>(%[[VALUE_h]]));
// IR-DEFAULT-NEXT:     }
// IR-DEFAULT-NEXT:     fn %[[VALUE_unreachable:[0-9]+]] @unreachable() -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-DEFAULT-NEXT:         if ne<i32>(const<i32>(0), const<i32>(0)) [folded=false]
// IR-DEFAULT-NEXT:             write<i32>(%[[VALUE_x]], shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(read<i32>(%[[VALUE_x]]), const<i32>(46)));
// IR-DEFAULT-NEXT:         while %[[VALUE0:[0-9]+]] ne<i32>(const<i32>(0), const<i32>(0))
// IR-DEFAULT-NEXT:             write<i32>(%[[VALUE_x]], shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(read<i32>(%[[VALUE_x]]), const<i32>(47)));
// IR-DEFAULT-NEXT:         return const<i32>(0);
// IR-DEFAULT-NEXT:         write<i32>(%[[VALUE_x]], shl<i32, overflow=ub, amount_out_of_range=ub, negative_left=ub>(read<i32>(%[[VALUE_x]]), const<i32>(51)));
// IR-DEFAULT-NEXT:     }
// IR-DEFAULT-NEXT: }
// SLATE-FILECHECK-END IR-DEFAULT
