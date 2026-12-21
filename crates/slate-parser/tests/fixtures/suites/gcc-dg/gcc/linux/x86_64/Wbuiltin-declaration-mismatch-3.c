/* PR c/83656 - missing -Wbuiltin-declaration-mismatch on declaration
   without prototype
   { dg-do compile }
   { dg-options "-std=gnu17 -fpermissive -Wbuiltin-declaration-mismatch" } */

typedef __SIZE_TYPE__ size_t;

/* Built-ins declared without a prototype are not diagnosed by default
   (without -Wextra) except when their return type doesn't match.  */
int abort ();       /* { dg-warning "\\\[-Wbuiltin-declaration-mismatch]" } */

/* Built-ins declared without a prototype are not diagnosed without -Wextra.  */
void exit ();
void* memcpy ();
void* memset ();


void test_call_abort (void)
{
  /* Verify that a valid call to abort() is not diagnosed.  */
  abort ();

  /* Unfortunately, the incompatible declaration above makes GCC "forget"
     that abort() is a built-in and so the invalid calls below aren't
     diagnosed.  The only saving grace is that the invalid declaration
     that differs in the return type is diagnosed by default. */
  abort (1);        /* { dg-warning "too many arguments to built-in function .abort. expecting 0" "pr?????" { xfail *-*-* } } */

  abort (1, 2);     /* { dg-warning "too many arguments" "pr?????" { xfail *-*-* } } */
}


void test_call_exit (void)
{
  /* Verify that valid calls to exit are not diagnosed.  */
  exit ('\0');
  exit (0);

  /* Also verify calls to the built-in.  */
  __builtin_exit ('\0');
  __builtin_exit (0);
  __builtin_exit (0.0);

  exit ();          /* { dg-warning "too few arguments to built-in function 'exit' expecting 1" } */

  exit (1, 2);      /* { dg-warning "too many arguments" } */

  /* Verify that passing incompatible arguments triggers a warning.  */
  exit ("");        /* { dg-warning "\\\[-Wint-conversion]" } */

  struct S { int i; } s = { 0 };
  exit (s);         /* { dg-warning "incompatible type for argument 1" } */
}


void test_call_memcpy (void *p, const void *q, size_t n)
{
  memcpy (p, q, n);

  memcpy ();        /* { dg-warning "too few arguments to built-in function 'memcpy' expecting 3" } */

  memcpy (p);       /* { dg-warning "too few arguments to built-in function 'memcpy' expecting 3" } */

  memcpy (p, q);     /* { dg-warning "too few arguments to built-in function 'memcpy' expecting 3" } */

  memcpy (q, p, n); /* { dg-warning "\\\[-Wdiscarded-qualifiers]" } */

  memcpy (p, n, q); /* { dg-warning "\\\[-Wint-conversion]" } */

  memcpy (p, q, n, 0); /* { dg-warning "too many arguments to built-in function 'memcpy' expecting 3" } */
}


typedef void* (memcpy_t)(void*, const void*, size_t);
typedef void* (memset_t)(void*, int, size_t);

void test_init (void)
{
  /* Verify that initialization of a pointer by the address of a built-in
     function of a matching type declared without a prototype doesn't
     trigger a warning...  */
  memset_t *pmemset = memset;

  /* ...but initialization by the address of an incompatible built-in
     does even without -Wextra.  */
  memcpy_t *pmemcpy = memset;           /* { dg-warning "\\\[-Wincompatible-pointer-types]" } */
}


void test_assign (void)
{
  /* Same as above but for assignment.  */
  memset_t *pmemset;
  pmemset = memset;

  memcpy_t *pmemcpy;
  pmemcpy = memset;                     /* { dg-warning "\\\[-Wincompatible-pointer-types]" } */
}


/* Verify that passing built-ins declared without a prototype to
   functions that expect a pointer to a function of a specific type
   is diagnosed.  Ditto for return statements.  */

void take_memcpy (memcpy_t*);
void take_any (int, ...);

memset_t* pass_args (int i)
{
  take_memcpy (memcpy);
  take_memcpy (memset);                 /* { dg-warning "\\\[-Wincompatible-pointer-types]" } */

  take_any (0, i ? memcpy : memset);    /* { dg-warning "\\\[-Wincompatible-pointer-types]" } */

  return memcpy;                        /* { dg-warning "\\\[-Wincompatible-pointer-types]" } */
}

// SLATE-FILECHECK-STD DEFAULT gnu17
// SLATE-FILECHECK-ARGS -fpermissive -Wbuiltin-declaration-mismatch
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
// DEFAULT-NEXT:     type @type[[TYPE_size_t:[0-9]+]] size_t = u64;
// DEFAULT-NEXT:     type @type[[TYPE_S:[0-9]+]] S = struct {
// DEFAULT-NEXT:         field0 i: i32;
// DEFAULT-NEXT:     } [size=4, align=4, offsets=[0]];
// DEFAULT-NEXT:     type @type[[TYPE_memcpy_t:[0-9]+]] memcpy_t = fn(ptr<void>, ptr<const void>, u64) -> ptr<void> [c="void *(void *, const void *, size_t)"];
// DEFAULT-NEXT:     type @type[[TYPE_memset_t:[0-9]+]] memset_t = fn(ptr<void>, i32, u64) -> ptr<void> [c="void *(void *, int, size_t)"];
// DEFAULT-NEXT:     global %[[VALUE_str:[0-9]+]] .str[[VALUE_str]]: array<i8, 1> [storage=static] = code_units<array<i8, 1>>([0]) [linkage=internal];
// DEFAULT-NEXT:     fn %[[VALUE_abort:[0-9]+]] @abort(unprototyped) -> i32 [linkage=external];
// DEFAULT-NEXT:     fn %[[VALUE_exit:[0-9]+]] @exit(unprototyped) -> void [linkage=external] [noreturn];
// DEFAULT-NEXT:     fn %[[VALUE_memcpy:[0-9]+]] @memcpy(unprototyped) -> ptr<void> [linkage=external];
// DEFAULT-NEXT:     fn %[[VALUE_memset:[0-9]+]] @memset(unprototyped) -> ptr<void> [linkage=external];
// DEFAULT-NEXT:     fn %[[VALUE_test_call_abort:[0-9]+]] @test_call_abort() -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         call<i32, signature=fn(unprototyped) -> i32>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         call<i32, signature=fn(unprototyped) -> i32>(%[[VALUE_abort]], const<i32>(1));
// DEFAULT-NEXT:         call<i32, signature=fn(unprototyped) -> i32>(%[[VALUE_abort]], const<i32>(1), const<i32>(2));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_test_call_exit:[0-9]+]] @test_call_exit() -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         call<void, signature=fn(i32) -> void>(%[[VALUE_exit]], const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32) -> void>(%[[VALUE_exit]], const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32) -> void>(%[[VALUE_exit]], const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32) -> void>(%[[VALUE_exit]], const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32) -> void>(%[[VALUE_exit]], float_to_int<i32, reason=arg, out_of_range=ub, exceptions=observable>(const<f64>(0.0)));
// DEFAULT-NEXT:         call<void, signature=fn(unprototyped) -> void>(%[[VALUE_exit]]);
// DEFAULT-NEXT:         call<void, signature=fn(unprototyped) -> void>(%[[VALUE_exit]], const<i32>(1), const<i32>(2));
// DEFAULT-NEXT:         call<void, signature=fn(i32) -> void>(%[[VALUE_exit]], ptr_to_int<i32, reason=arg>(array_decay<ptr<i8>, length=Some(1)>(%[[VALUE_str]])));
// DEFAULT-NEXT:         let %[[VALUE_s:[0-9]+]] s: @type[[TYPE_S]] [storage=automatic] = aggregate<@type[[TYPE_S]], zero_fill=false>(field0 = const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(unprototyped) -> void, abi=sysv64(native_c) -> void>(%[[VALUE_exit]], copy<@type[[TYPE_S]], reason=vararg>(read<@type[[TYPE_S]]>(%[[VALUE_s]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_test_call_memcpy:[0-9]+]] @test_call_memcpy(%[[VALUE_p:[0-9]+]] p: ptr<void>, %[[VALUE_q:[0-9]+]] q: ptr<const void>, %[[VALUE_n:[0-9]+]] n: u64 [c="size_t"]) -> void [linkage=external] [fallthrough=ret_void] [c="void(void *, const void *, size_t)"] {
// DEFAULT-NEXT:         call<ptr<void>, signature=fn(ptr<void>, ptr<const void>, u64) -> ptr<void>>(%[[VALUE_memcpy]], read<ptr<void>>(%[[VALUE_p]]), read<ptr<const void>>(%[[VALUE_q]]), reinterpret<u64, reason=arg>(read<u64>(%[[VALUE_n]]) [c="size_t"]) [c="__size_t"]);
// DEFAULT-NEXT:         call<ptr<void>, signature=fn(unprototyped) -> ptr<void>>(%[[VALUE_memcpy]]);
// DEFAULT-NEXT:         call<ptr<void>, signature=fn(unprototyped) -> ptr<void>>(%[[VALUE_memcpy]], read<ptr<void>>(%[[VALUE_p]]));
// DEFAULT-NEXT:         call<ptr<void>, signature=fn(unprototyped) -> ptr<void>>(%[[VALUE_memcpy]], read<ptr<void>>(%[[VALUE_p]]), read<ptr<const void>>(%[[VALUE_q]]));
// DEFAULT-NEXT:         call<ptr<void>, signature=fn(ptr<void>, ptr<const void>, u64) -> ptr<void>>(%[[VALUE_memcpy]], pointer_cast<ptr<void>, reason=arg>(read<ptr<const void>>(%[[VALUE_q]])), pointer_cast<ptr<const void>, reason=arg>(read<ptr<void>>(%[[VALUE_p]])), reinterpret<u64, reason=arg>(read<u64>(%[[VALUE_n]]) [c="size_t"]) [c="__size_t"]);
// DEFAULT-NEXT:         call<ptr<void>, signature=fn(ptr<void>, ptr<const void>, u64) -> ptr<void>>(%[[VALUE_memcpy]], read<ptr<void>>(%[[VALUE_p]]), int_to_ptr<ptr<const void>, reason=arg>(read<u64>(%[[VALUE_n]]) [c="size_t"]), ptr_to_int<u64, reason=arg>(read<ptr<const void>>(%[[VALUE_q]])) [c="__size_t"]);
// DEFAULT-NEXT:         call<ptr<void>, signature=fn(unprototyped) -> ptr<void>>(%[[VALUE_memcpy]], read<ptr<void>>(%[[VALUE_p]]), read<ptr<const void>>(%[[VALUE_q]]), read<u64>(%[[VALUE_n]]) [c="size_t"], const<i32>(0));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_test_init:[0-9]+]] @test_init() -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         let %[[VALUE_pmemset:[0-9]+]] pmemset: ptr<fn(ptr<void>, i32, u64) -> ptr<void>> [storage=automatic] = pointer_cast<ptr<fn(ptr<void>, i32, u64) -> ptr<void>>, reason=assign>(function_decay<ptr<fn(unprototyped) -> ptr<void>>>(%[[VALUE_memset]])) [c="memset_t *"] [c="memset_t *"];
// DEFAULT-NEXT:         let %[[VALUE_pmemcpy:[0-9]+]] pmemcpy: ptr<fn(ptr<void>, ptr<const void>, u64) -> ptr<void>> [storage=automatic] = pointer_cast<ptr<fn(ptr<void>, ptr<const void>, u64) -> ptr<void>>, reason=assign>(function_decay<ptr<fn(unprototyped) -> ptr<void>>>(%[[VALUE_memset]])) [c="memcpy_t *"] [c="memcpy_t *"];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_test_assign:[0-9]+]] @test_assign() -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         let %[[VALUE_pmemset_2:[0-9]+]] pmemset: ptr<fn(ptr<void>, i32, u64) -> ptr<void>> [storage=automatic] [c="memset_t *"];
// DEFAULT-NEXT:         write<ptr<fn(ptr<void>, i32, u64) -> ptr<void>>>(%[[VALUE_pmemset_2]], pointer_cast<ptr<fn(ptr<void>, i32, u64) -> ptr<void>>, reason=assign>(function_decay<ptr<fn(unprototyped) -> ptr<void>>>(%[[VALUE_memset]])) [c="memset_t *"]) [c="memset_t *"];
// DEFAULT-NEXT:         let %[[VALUE_pmemcpy_2:[0-9]+]] pmemcpy: ptr<fn(ptr<void>, ptr<const void>, u64) -> ptr<void>> [storage=automatic] [c="memcpy_t *"];
// DEFAULT-NEXT:         write<ptr<fn(ptr<void>, ptr<const void>, u64) -> ptr<void>>>(%[[VALUE_pmemcpy_2]], pointer_cast<ptr<fn(ptr<void>, ptr<const void>, u64) -> ptr<void>>, reason=assign>(function_decay<ptr<fn(unprototyped) -> ptr<void>>>(%[[VALUE_memset]])) [c="memcpy_t *"]) [c="memcpy_t *"];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_take_memcpy:[0-9]+]] @take_memcpy(%[[VALUE0:[0-9]+]] <unnamed>: ptr<fn(ptr<void>, ptr<const void>, u64) -> ptr<void>> [c="memcpy_t *"]) -> void [linkage=external] [c="void(memcpy_t *)"];
// DEFAULT-NEXT:     fn %[[VALUE_take_any:[0-9]+]] @take_any(%[[VALUE1:[0-9]+]] <unnamed>: i32, ...) -> void [linkage=external];
// DEFAULT-NEXT:     fn %[[VALUE_pass_args:[0-9]+]] @pass_args(%[[VALUE_i:[0-9]+]] i: i32) -> ptr<fn(ptr<void>, i32, u64) -> ptr<void>> [linkage=external] [fallthrough=ub_if_used] [c="memset_t *(int)"] {
// DEFAULT-NEXT:         call<void, signature=fn(ptr<fn(ptr<void>, ptr<const void>, u64) -> ptr<void>>) -> void>(%[[VALUE_take_memcpy]], pointer_cast<ptr<fn(ptr<void>, ptr<const void>, u64) -> ptr<void>>, reason=arg>(function_decay<ptr<fn(unprototyped) -> ptr<void>>>(%[[VALUE_memcpy]])) [c="memcpy_t *"]);
// DEFAULT-NEXT:         call<void, signature=fn(ptr<fn(ptr<void>, ptr<const void>, u64) -> ptr<void>>) -> void>(%[[VALUE_take_memcpy]], pointer_cast<ptr<fn(ptr<void>, ptr<const void>, u64) -> ptr<void>>, reason=arg>(function_decay<ptr<fn(unprototyped) -> ptr<void>>>(%[[VALUE_memset]])) [c="memcpy_t *"]);
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void>(%[[VALUE_take_any]], const<i32>(0), conditional<ptr<fn(unprototyped) -> ptr<void>>>(ne<i32>(read<i32>(%[[VALUE_i]]), const<i32>(0)), function_decay<ptr<fn(unprototyped) -> ptr<void>>>(%[[VALUE_memcpy]]), function_decay<ptr<fn(unprototyped) -> ptr<void>>>(%[[VALUE_memset]])));
// DEFAULT-NEXT:         return pointer_cast<ptr<fn(ptr<void>, i32, u64) -> ptr<void>>, reason=return>(function_decay<ptr<fn(unprototyped) -> ptr<void>>>(%[[VALUE_memcpy]])) [c="memset_t *"];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
