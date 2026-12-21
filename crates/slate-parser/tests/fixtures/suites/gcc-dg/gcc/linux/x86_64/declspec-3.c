/* Test declaration specifiers.  Test diagnosis of storage class
   specifiers not at start.  */
/* Origin: Joseph Myers <jsm@polyomino.org.uk> */
/* { dg-do compile } */
/* { dg-options "-Wold-style-declaration" } */

static int x0;
int static x1; /* { dg-warning "not at beginning" } */

extern int x2;
int extern x3; /* { dg-warning "not at beginning" } */

typedef int x4;
int typedef x5; /* { dg-warning "not at beginning" } */

void g (int);

void
f (void)
{
  auto int x6 = 0;
  int auto x7 = 0; /* { dg-warning "not at beginning" } */
  register int x8 = 0;
  int register x9 = 0; /* { dg-warning "not at beginning" } */
  g (x6 + x7 + x8 + x9);
}

const static int x10; /* { dg-warning "not at beginning" } */

/* Attributes are OK before storage class specifiers, since some
   attributes are like such specifiers themselves.  */

__attribute__((format(printf, 1, 2))) static void h (const char *, ...);
__attribute__((format(printf, 1, 2))) void static i (const char *, ...); /* { dg-warning "not at beginning" } */

// SLATE-FILECHECK-STD DEFAULT gnu23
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
// DEFAULT-NEXT:     type @type[[TYPE_x4:[0-9]+]] x4 = i32;
// DEFAULT-NEXT:     type @type[[TYPE_x5:[0-9]+]] x5 = i32;
// DEFAULT-NEXT:     global %[[VALUE_x0:[0-9]+]] x0: i32 [storage=static] [linkage=internal];
// DEFAULT-NEXT:     global %[[VALUE_x1:[0-9]+]] x1: i32 [storage=static] [linkage=internal];
// DEFAULT-NEXT:     extern %[[VALUE_x2:[0-9]+]] x2: i32 [storage=static] [linkage=external];
// DEFAULT-NEXT:     extern %[[VALUE_x3:[0-9]+]] x3: i32 [storage=static] [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_x10:[0-9]+]] x10: i32 [storage=static] [const] [linkage=internal];
// DEFAULT-NEXT:     fn %[[VALUE_g:[0-9]+]] @g(%[[VALUE0:[0-9]+]] <unnamed>: i32) -> void [linkage=external];
// DEFAULT-NEXT:     fn %[[VALUE_f:[0-9]+]] @f() -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         let %[[VALUE_x6:[0-9]+]] x6: i32 [storage=automatic] = const<i32>(0);
// DEFAULT-NEXT:         let %[[VALUE_x7:[0-9]+]] x7: i32 [storage=automatic] = const<i32>(0);
// DEFAULT-NEXT:         let %[[VALUE_x8:[0-9]+]] x8: i32 [storage=automatic] = const<i32>(0);
// DEFAULT-NEXT:         let %[[VALUE_x9:[0-9]+]] x9: i32 [storage=automatic] = const<i32>(0);
// DEFAULT-NEXT:         call<void, signature=fn(i32) -> void>(%[[VALUE_g]], add<i32, overflow=ub>(add<i32, overflow=ub>(add<i32, overflow=ub>(read<i32>(%[[VALUE_x6]]), read<i32>(%[[VALUE_x7]])), read<i32>(%[[VALUE_x8]])), read<i32>(%[[VALUE_x9]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_h:[0-9]+]] @h(%[[VALUE1:[0-9]+]] <unnamed>: ptr<const i8>, ...) -> void [linkage=internal];
// DEFAULT-NEXT:     fn %[[VALUE_i:[0-9]+]] @i(%[[VALUE2:[0-9]+]] <unnamed>: ptr<const i8>, ...) -> void [linkage=internal];
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
