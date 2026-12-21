/* { dg-options "-std=gnu89" } */

/* Overview test for C permerrors.  This test should be kept in sync with the
   other permerror-* tests.  If new permerrors are added, test cases should be
   added to this and the other files.  */

void
implicit_function_declaration (void)
{
  f1 (); /* { dg-bogus "-Wimplicit-function-declaration" } */
}

extern implicit_int_1; /* { dg-bogus "-Wimplicit-int" } */
typedef implicit_int_2; /* { dg-bogus "-Wimplicit-int" } */
extern implicit_int_3 (void); /* { dg-bogus "-Wimplicit-int" } */
implicit_int_4 (i) /* { dg-bogus "-Wimplicit-int" } */
/* Directive here in the other files.  */
{
  (const) 0; /* { dg-bogus "-Wimplicit-int" } */
}

extern int missing_parameter_type (i); /* { dg-warning "parameter names \\\(without types\\\) in function declaration \\\[-Wdeclaration-missing-parameter-type\\\]" } */


int *
int_conversion_1 (int flag)
{
  void f2 (int *);
  flag ? "1" : 1; /* { dg-warning "pointer/integer type mismatch in conditional expression \\\[-Wint-conversion\\\]" } */
  flag ? 1 : "1"; /* { dg-warning "pointer/integer type mismatch in conditional expression \\\[-Wint-conversion\\\]" } */
  f2 (flag); /* { dg-warning "passing argument 1 of 'f2' makes pointer from integer without a cast \\\[-Wint-conversion\\\]" } */
  {
    int i1 = &flag; /* { dg-warning "initialization of 'int' from 'int \\\*' makes integer from pointer without a cast \\\[-Wint-conversion\\\]" } */
    i1 = &flag; /* { dg-warning "assignment to 'int' from 'int \\\*' makes integer from pointer without a cast \\\[-Wint-conversion\\\]" } */
  }
  return flag; /* { dg-warning "returning 'int' from a function with return type 'int \\\*' makes pointer from integer without a cast \\\[-Wint-conversion\\\]" } */
}

int
int_conversion_2 (int flag)
{
  void f3 (int);
  f3 (&flag); /* { dg-warning "passing argument 1 of 'f3' makes integer from pointer without a cast \\\[-Wint-conversion\\\]" } */
  {
    int *i1 = flag; /* { dg-warning "initialization of 'int \\\*' from 'int' makes pointer from integer without a cast \\\[-Wint-conversion\\\]" } */
    i1 = flag; /* { dg-warning "assignment to 'int \\\*' from 'int' makes pointer from integer without a cast \\\[-Wint-conversion\\\]" } */
  }
  return &flag; /* { dg-warning "returning 'int \\\*' from a function with return type 'int' makes integer from pointer without a cast \\\[-Wint-conversion\\\]" } */
}

int *
incompatible_pointer_types (int flag)
{
  void f4 (int *);
  flag ? __builtin_abs : __builtin_labs; /* { dg-warning "pointer type mismatch in conditional expression \\\[-Wincompatible-pointer-types\\\]" } */
  {
    int *p1 = __builtin_abs; /* { dg-warning "initialization of 'int \\\*' from pointer to '__builtin_abs' with incompatible type 'int \\\(\\\*\\\)\\\(int\\\)' \\\[-Wincompatible-pointer-types\\\]" } */
    p1 = __builtin_abs; /* { dg-warning "assignment to 'int \\\*' from pointer to '__builtin_abs' with incompatible type 'int \\\(\\\*\\\)\\\(int\\\)' \\\[-Wincompatible-pointer-types\\\]" } */
  }
  {
    int *p2 = incompatible_pointer_types; /* { dg-warning "initialization of 'int \\\*' from incompatible pointer type 'int \\\* \\\(\\\*\\\)\\\(int\\\)' \\\[-Wincompatible-pointer-types\\\]" } */
    p2 = incompatible_pointer_types; /* { dg-warning "assignment to 'int \\\*' from incompatible pointer type 'int \\\* \\\(\\\*\\\)\\\(int\\\)' \\\[-Wincompatible-pointer-types\\\]" } */
    {
      int *p3 = &p2; /* { dg-warning "initialization of 'int \\\*' from incompatible pointer type 'int \\\*\\\*' \\\[-Wincompatible-pointer-types\\\]" } */
      p3 = &p2; /* { dg-warning "assignment to 'int \\\*' from incompatible pointer type 'int \\\*\\\*' \\\[-Wincompatible-pointer-types\\\]" } */
    }
    f4 (&p2); /* { dg-warning "passing argument 1 of 'f4' from incompatible pointer type \\\[-Wincompatible-pointer-types\\\]" } */
  }
  if (flag)
    return __builtin_abs; /* { dg-warning "returning pointer to '__builtin_abs' of type 'int \\\(\\\*\\\)\\\(int\\\)' from a function with incompatible type 'int \\\*' \\\[-Wincompatible-pointer-types\\\]" } */
  else
    return incompatible_pointer_types; /* { dg-warning "returning 'int \\\* \\\(\\\*\\\)\\\(int\\\)' from a function with incompatible return type 'int \\\*' \\\[-Wincompatible-pointer-types\\\]" } */
}

void
return_mismatch_1 (void)
{
  return 0; /* { dg-warning "'return' with a value, in function returning void \\\[-Wreturn-mismatch\\\]" } */
}

int
return_mismatch_2 (void)
{
  return; /* { dg-bogus "-Wreturn-mismatch" } */
}

// SLATE-FILECHECK-STD DEFAULT gnu89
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
// DEFAULT-NEXT:     type @type[[TYPE_implicit_int_2:[0-9]+]] implicit_int_2 = i32;
// DEFAULT-NEXT:     extern %[[VALUE_implicit_int_1:[0-9]+]] implicit_int_1: i32 [storage=static] [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_str:[0-9]+]] .str[[VALUE_str]]: array<i8, 2> [storage=static] = code_units<array<i8, 2>>([49, 0]) [linkage=internal];
// DEFAULT-NEXT:     global %[[VALUE_str_2:[0-9]+]] .str[[VALUE_str_2]]: array<i8, 2> [storage=static] = code_units<array<i8, 2>>([49, 0]) [linkage=internal];
// DEFAULT-NEXT:     fn %[[VALUE_f1:[0-9]+]] @f1(unprototyped) -> i32 [linkage=external];
// DEFAULT-NEXT:     fn %[[VALUE_implicit_function_declaration:[0-9]+]] @implicit_function_declaration() -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         call<i32, signature=fn(unprototyped) -> i32>(%[[VALUE_f1]]);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_implicit_int_3:[0-9]+]] @implicit_int_3() -> i32 [linkage=external];
// DEFAULT-NEXT:     fn %[[VALUE_implicit_int_4:[0-9]+]] @implicit_int_4(%[[VALUE_i:[0-9]+]] i: i32) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         const<i32>(0);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_missing_parameter_type:[0-9]+]] @missing_parameter_type(unprototyped) -> i32 [linkage=external];
// DEFAULT-NEXT:     fn %[[VALUE_f2:[0-9]+]] @f2(%[[VALUE0:[0-9]+]] <unnamed>: ptr<i32>) -> void [linkage=external];
// DEFAULT-NEXT:     fn %[[VALUE_int_conversion_1:[0-9]+]] @int_conversion_1(%[[VALUE_flag:[0-9]+]] flag: i32) -> ptr<i32> [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         conditional<ptr<i8>>(ne<i32>(read<i32>(%[[VALUE_flag]]), const<i32>(0)), array_decay<ptr<i8>, length=Some(2)>(%[[VALUE_str]]), int_to_ptr<ptr<i8>, reason=usual_arith>(const<i32>(1)));
// DEFAULT-NEXT:         conditional<ptr<i8>>(ne<i32>(read<i32>(%[[VALUE_flag]]), const<i32>(0)), int_to_ptr<ptr<i8>, reason=usual_arith>(const<i32>(1)), array_decay<ptr<i8>, length=Some(2)>(%[[VALUE_str_2]]));
// DEFAULT-NEXT:         call<void, signature=fn(ptr<i32>) -> void>(%[[VALUE_f2]], int_to_ptr<ptr<i32>, reason=arg>(read<i32>(%[[VALUE_flag]])));
// DEFAULT-NEXT:         {
// DEFAULT-NEXT:             let %[[VALUE_i1:[0-9]+]] i1: i32 [storage=automatic] = ptr_to_int<i32, reason=assign>(addr_of<ptr<i32>>(%[[VALUE_flag]]));
// DEFAULT-NEXT:             write<i32>(%[[VALUE_i1]], ptr_to_int<i32, reason=assign>(addr_of<ptr<i32>>(%[[VALUE_flag]])));
// DEFAULT-NEXT:         }
// DEFAULT-NEXT:         return int_to_ptr<ptr<i32>, reason=return>(read<i32>(%[[VALUE_flag]]));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_f3:[0-9]+]] @f3(%[[VALUE1:[0-9]+]] <unnamed>: i32) -> void [linkage=external];
// DEFAULT-NEXT:     fn %[[VALUE_int_conversion_2:[0-9]+]] @int_conversion_2(%[[VALUE_flag_2:[0-9]+]] flag: i32) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         call<void, signature=fn(i32) -> void>(%[[VALUE_f3]], ptr_to_int<i32, reason=arg>(addr_of<ptr<i32>>(%[[VALUE_flag_2]])));
// DEFAULT-NEXT:         {
// DEFAULT-NEXT:             let %[[VALUE_i1_2:[0-9]+]] i1: ptr<i32> [storage=automatic] = int_to_ptr<ptr<i32>, reason=assign>(read<i32>(%[[VALUE_flag_2]]));
// DEFAULT-NEXT:             write<ptr<i32>>(%[[VALUE_i1_2]], int_to_ptr<ptr<i32>, reason=assign>(read<i32>(%[[VALUE_flag_2]])));
// DEFAULT-NEXT:         }
// DEFAULT-NEXT:         return ptr_to_int<i32, reason=return>(addr_of<ptr<i32>>(%[[VALUE_flag_2]]));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_f4:[0-9]+]] @f4(%[[VALUE2:[0-9]+]] <unnamed>: ptr<i32>) -> void [linkage=external];
// DEFAULT-NEXT:     fn %[[VALUE_abs:[0-9]+]] @abs(%[[VALUE3:[0-9]+]] <unnamed>: i32) -> i32 [linkage=external] [memory=none];
// DEFAULT-NEXT:     fn %[[VALUE_labs:[0-9]+]] @labs(%[[VALUE4:[0-9]+]] <unnamed>: i64) -> i64 [linkage=external] [memory=none];
// DEFAULT-NEXT:     fn %[[VALUE_incompatible_pointer_types:[0-9]+]] @incompatible_pointer_types(%[[VALUE_flag_3:[0-9]+]] flag: i32) -> ptr<i32> [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         conditional<ptr<void>>(ne<i32>(read<i32>(%[[VALUE_flag_3]]), const<i32>(0)), pointer_cast<ptr<void>, reason=usual_arith>(function_decay<ptr<fn(i32) -> i32>>(%[[VALUE_abs]])), pointer_cast<ptr<void>, reason=usual_arith>(function_decay<ptr<fn(i64) -> i64>>(%[[VALUE_labs]])));
// DEFAULT-NEXT:         {
// DEFAULT-NEXT:             let %[[VALUE_p1:[0-9]+]] p1: ptr<i32> [storage=automatic] = pointer_cast<ptr<i32>, reason=assign>(function_decay<ptr<fn(i32) -> i32>>(%[[VALUE_abs]]));
// DEFAULT-NEXT:             write<ptr<i32>>(%[[VALUE_p1]], pointer_cast<ptr<i32>, reason=assign>(function_decay<ptr<fn(i32) -> i32>>(%[[VALUE_abs]])));
// DEFAULT-NEXT:         }
// DEFAULT-NEXT:         {
// DEFAULT-NEXT:             let %[[VALUE_p2:[0-9]+]] p2: ptr<i32> [storage=automatic] = pointer_cast<ptr<i32>, reason=assign>(function_decay<ptr<fn(i32) -> ptr<i32>>>(%[[VALUE_incompatible_pointer_types]]));
// DEFAULT-NEXT:             write<ptr<i32>>(%[[VALUE_p2]], pointer_cast<ptr<i32>, reason=assign>(function_decay<ptr<fn(i32) -> ptr<i32>>>(%[[VALUE_incompatible_pointer_types]])));
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 let %[[VALUE_p3:[0-9]+]] p3: ptr<i32> [storage=automatic] = pointer_cast<ptr<i32>, reason=assign>(addr_of<ptr<ptr<i32>>>(%[[VALUE_p2]]));
// DEFAULT-NEXT:                 write<ptr<i32>>(%[[VALUE_p3]], pointer_cast<ptr<i32>, reason=assign>(addr_of<ptr<ptr<i32>>>(%[[VALUE_p2]])));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:             call<void, signature=fn(ptr<i32>) -> void>(%[[VALUE_f4]], pointer_cast<ptr<i32>, reason=arg>(addr_of<ptr<ptr<i32>>>(%[[VALUE_p2]])));
// DEFAULT-NEXT:         }
// DEFAULT-NEXT:         if ne<i32>(read<i32>(%[[VALUE_flag_3]]), const<i32>(0))
// DEFAULT-NEXT:             return pointer_cast<ptr<i32>, reason=return>(function_decay<ptr<fn(i32) -> i32>>(%[[VALUE_abs]]));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             return pointer_cast<ptr<i32>, reason=return>(function_decay<ptr<fn(i32) -> ptr<i32>>>(%[[VALUE_incompatible_pointer_types]]));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_return_mismatch_1:[0-9]+]] @return_mismatch_1() -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         const<i32>(0);
// DEFAULT-NEXT:         return;
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_return_mismatch_2:[0-9]+]] @return_mismatch_2() -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         return;
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
