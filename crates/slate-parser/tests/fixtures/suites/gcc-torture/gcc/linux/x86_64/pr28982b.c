/* { dg-require-stack-size "0x80100" } */

/* Like pr28982a.c, but with the spill slots outside the range of
   a single sp-based load on ARM.  This test tests for cases where
   the addresses in the base and index reloads require further reloads.  */
#define NITER 4
#define NVARS 20
#define MULTI(X)                                                               \
  X(0), X(1), X(2), X(3), X(4), X(5), X(6), X(7), X(8), X(9), X(10), X(11),    \
      X(12), X(13), X(14), X(15), X(16), X(17), X(18), X(19)

#define DECLAREI(INDEX) inc##INDEX = incs[INDEX]
#define DECLAREF(INDEX) *ptr##INDEX = ptrs[INDEX], result##INDEX = 0
#define LOOP(INDEX)     result##INDEX += *ptr##INDEX, ptr##INDEX += inc##INDEX
#define COPYOUT(INDEX)  results[INDEX] = result##INDEX

float *ptrs[NVARS];
float  results[NVARS];
int    incs[NVARS];

struct big {
  int i[0x10000];
};
void __attribute__((noinline)) bar(struct big b) { incs[0] += b.i[0]; }

void __attribute__((noinline)) foo(int n) {
  struct big b = {};
  int        MULTI(DECLAREI);
  float      MULTI(DECLAREF);
  while (n--)
    MULTI(LOOP);
  MULTI(COPYOUT);
  bar(b);
}

float input[NITER * NVARS];

int main(void) {
  int i;

  for (i = 0; i < NVARS; i++)
    ptrs[i] = input + i, incs[i] = i;
  for (i = 0; i < NITER * NVARS; i++)
    input[i] = i;
  foo(NITER);
  for (i = 0; i < NVARS; i++)
    if (results[i] != i * NITER * (NITER + 1) / 2)
      return 1;
  return 0;
}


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
// DEFAULT-NEXT:     type @type[[TYPE_big:[0-9]+]] big = struct {
// DEFAULT-NEXT:         field0 i: array<i32, 65536>;
// DEFAULT-NEXT:     } [size=262144, align=4, offsets=[0]];
// DEFAULT-NEXT:     global %[[VALUE_ptrs:[0-9]+]] ptrs: array<ptr<f32>, 20> [storage=static] [align=16] [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_results:[0-9]+]] results: array<f32, 20> [storage=static] [align=16] [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_incs:[0-9]+]] incs: array<i32, 20> [storage=static] [align=16] [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_input:[0-9]+]] input: array<f32, 80> [storage=static] [align=16] [linkage=external];
// DEFAULT-NEXT:     fn %[[VALUE_bar:[0-9]+]] @bar(%[[VALUE_b:[0-9]+]] b: @type[[TYPE_big]]) -> void [linkage=external] [inline=never] [definition=emitted] [abi=sysv64(native_c) -> void] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<i32, result=new>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(array_decay<ptr<i32>, length=Some(20)>(%[[VALUE_incs]]), const<i32>(0))), add<i32, overflow=ub>(old<i32>, read<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(array_decay<ptr<i32>, length=Some(65536)>(field0(%[[VALUE_b]])), const<i32>(0))))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_foo:[0-9]+]] @foo(%[[VALUE_n:[0-9]+]] n: i32) -> void [linkage=external] [inline=never] [definition=emitted] [fallthrough=ret_void] {
// DEFAULT-NEXT:         let %[[VALUE_b_2:[0-9]+]] b: @type[[TYPE_big]] [storage=automatic] = aggregate<@type[[TYPE_big]], zero_fill=true>();
// DEFAULT-NEXT:         let %[[VALUE_inc0:[0-9]+]] inc0: i32 [storage=automatic] = read<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(array_decay<ptr<i32>, length=Some(20)>(%[[VALUE_incs]]), const<i32>(0))));
// DEFAULT-NEXT:         let %[[VALUE_inc1:[0-9]+]] inc1: i32 [storage=automatic] = read<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(array_decay<ptr<i32>, length=Some(20)>(%[[VALUE_incs]]), const<i32>(1))));
// DEFAULT-NEXT:         let %[[VALUE_inc2:[0-9]+]] inc2: i32 [storage=automatic] = read<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(array_decay<ptr<i32>, length=Some(20)>(%[[VALUE_incs]]), const<i32>(2))));
// DEFAULT-NEXT:         let %[[VALUE_inc3:[0-9]+]] inc3: i32 [storage=automatic] = read<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(array_decay<ptr<i32>, length=Some(20)>(%[[VALUE_incs]]), const<i32>(3))));
// DEFAULT-NEXT:         let %[[VALUE_inc4:[0-9]+]] inc4: i32 [storage=automatic] = read<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(array_decay<ptr<i32>, length=Some(20)>(%[[VALUE_incs]]), const<i32>(4))));
// DEFAULT-NEXT:         let %[[VALUE_inc5:[0-9]+]] inc5: i32 [storage=automatic] = read<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(array_decay<ptr<i32>, length=Some(20)>(%[[VALUE_incs]]), const<i32>(5))));
// DEFAULT-NEXT:         let %[[VALUE_inc6:[0-9]+]] inc6: i32 [storage=automatic] = read<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(array_decay<ptr<i32>, length=Some(20)>(%[[VALUE_incs]]), const<i32>(6))));
// DEFAULT-NEXT:         let %[[VALUE_inc7:[0-9]+]] inc7: i32 [storage=automatic] = read<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(array_decay<ptr<i32>, length=Some(20)>(%[[VALUE_incs]]), const<i32>(7))));
// DEFAULT-NEXT:         let %[[VALUE_inc8:[0-9]+]] inc8: i32 [storage=automatic] = read<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(array_decay<ptr<i32>, length=Some(20)>(%[[VALUE_incs]]), const<i32>(8))));
// DEFAULT-NEXT:         let %[[VALUE_inc9:[0-9]+]] inc9: i32 [storage=automatic] = read<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(array_decay<ptr<i32>, length=Some(20)>(%[[VALUE_incs]]), const<i32>(9))));
// DEFAULT-NEXT:         let %[[VALUE_inc10:[0-9]+]] inc10: i32 [storage=automatic] = read<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(array_decay<ptr<i32>, length=Some(20)>(%[[VALUE_incs]]), const<i32>(10))));
// DEFAULT-NEXT:         let %[[VALUE_inc11:[0-9]+]] inc11: i32 [storage=automatic] = read<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(array_decay<ptr<i32>, length=Some(20)>(%[[VALUE_incs]]), const<i32>(11))));
// DEFAULT-NEXT:         let %[[VALUE_inc12:[0-9]+]] inc12: i32 [storage=automatic] = read<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(array_decay<ptr<i32>, length=Some(20)>(%[[VALUE_incs]]), const<i32>(12))));
// DEFAULT-NEXT:         let %[[VALUE_inc13:[0-9]+]] inc13: i32 [storage=automatic] = read<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(array_decay<ptr<i32>, length=Some(20)>(%[[VALUE_incs]]), const<i32>(13))));
// DEFAULT-NEXT:         let %[[VALUE_inc14:[0-9]+]] inc14: i32 [storage=automatic] = read<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(array_decay<ptr<i32>, length=Some(20)>(%[[VALUE_incs]]), const<i32>(14))));
// DEFAULT-NEXT:         let %[[VALUE_inc15:[0-9]+]] inc15: i32 [storage=automatic] = read<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(array_decay<ptr<i32>, length=Some(20)>(%[[VALUE_incs]]), const<i32>(15))));
// DEFAULT-NEXT:         let %[[VALUE_inc16:[0-9]+]] inc16: i32 [storage=automatic] = read<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(array_decay<ptr<i32>, length=Some(20)>(%[[VALUE_incs]]), const<i32>(16))));
// DEFAULT-NEXT:         let %[[VALUE_inc17:[0-9]+]] inc17: i32 [storage=automatic] = read<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(array_decay<ptr<i32>, length=Some(20)>(%[[VALUE_incs]]), const<i32>(17))));
// DEFAULT-NEXT:         let %[[VALUE_inc18:[0-9]+]] inc18: i32 [storage=automatic] = read<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(array_decay<ptr<i32>, length=Some(20)>(%[[VALUE_incs]]), const<i32>(18))));
// DEFAULT-NEXT:         let %[[VALUE_inc19:[0-9]+]] inc19: i32 [storage=automatic] = read<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(array_decay<ptr<i32>, length=Some(20)>(%[[VALUE_incs]]), const<i32>(19))));
// DEFAULT-NEXT:         let %[[VALUE_ptr0:[0-9]+]] ptr0: ptr<f32> [storage=automatic] = read<ptr<f32>>(deref(ptr_offset<ptr<ptr<f32>>, subtract=false, element=ptr<f32>, overflow=ub>(array_decay<ptr<ptr<f32>>, length=Some(20)>(%[[VALUE_ptrs]]), const<i32>(0))));
// DEFAULT-NEXT:         let %[[VALUE_result0:[0-9]+]] result0: f32 [storage=automatic] = int_to_float<f32, reason=assign, exact=false, rounding=nearest_even, exceptions=observable>(const<i32>(0));
// DEFAULT-NEXT:         let %[[VALUE_ptr1:[0-9]+]] ptr1: ptr<f32> [storage=automatic] = read<ptr<f32>>(deref(ptr_offset<ptr<ptr<f32>>, subtract=false, element=ptr<f32>, overflow=ub>(array_decay<ptr<ptr<f32>>, length=Some(20)>(%[[VALUE_ptrs]]), const<i32>(1))));
// DEFAULT-NEXT:         let %[[VALUE_result1:[0-9]+]] result1: f32 [storage=automatic] = int_to_float<f32, reason=assign, exact=false, rounding=nearest_even, exceptions=observable>(const<i32>(0));
// DEFAULT-NEXT:         let %[[VALUE_ptr2:[0-9]+]] ptr2: ptr<f32> [storage=automatic] = read<ptr<f32>>(deref(ptr_offset<ptr<ptr<f32>>, subtract=false, element=ptr<f32>, overflow=ub>(array_decay<ptr<ptr<f32>>, length=Some(20)>(%[[VALUE_ptrs]]), const<i32>(2))));
// DEFAULT-NEXT:         let %[[VALUE_result2:[0-9]+]] result2: f32 [storage=automatic] = int_to_float<f32, reason=assign, exact=false, rounding=nearest_even, exceptions=observable>(const<i32>(0));
// DEFAULT-NEXT:         let %[[VALUE_ptr3:[0-9]+]] ptr3: ptr<f32> [storage=automatic] = read<ptr<f32>>(deref(ptr_offset<ptr<ptr<f32>>, subtract=false, element=ptr<f32>, overflow=ub>(array_decay<ptr<ptr<f32>>, length=Some(20)>(%[[VALUE_ptrs]]), const<i32>(3))));
// DEFAULT-NEXT:         let %[[VALUE_result3:[0-9]+]] result3: f32 [storage=automatic] = int_to_float<f32, reason=assign, exact=false, rounding=nearest_even, exceptions=observable>(const<i32>(0));
// DEFAULT-NEXT:         let %[[VALUE_ptr4:[0-9]+]] ptr4: ptr<f32> [storage=automatic] = read<ptr<f32>>(deref(ptr_offset<ptr<ptr<f32>>, subtract=false, element=ptr<f32>, overflow=ub>(array_decay<ptr<ptr<f32>>, length=Some(20)>(%[[VALUE_ptrs]]), const<i32>(4))));
// DEFAULT-NEXT:         let %[[VALUE_result4:[0-9]+]] result4: f32 [storage=automatic] = int_to_float<f32, reason=assign, exact=false, rounding=nearest_even, exceptions=observable>(const<i32>(0));
// DEFAULT-NEXT:         let %[[VALUE_ptr5:[0-9]+]] ptr5: ptr<f32> [storage=automatic] = read<ptr<f32>>(deref(ptr_offset<ptr<ptr<f32>>, subtract=false, element=ptr<f32>, overflow=ub>(array_decay<ptr<ptr<f32>>, length=Some(20)>(%[[VALUE_ptrs]]), const<i32>(5))));
// DEFAULT-NEXT:         let %[[VALUE_result5:[0-9]+]] result5: f32 [storage=automatic] = int_to_float<f32, reason=assign, exact=false, rounding=nearest_even, exceptions=observable>(const<i32>(0));
// DEFAULT-NEXT:         let %[[VALUE_ptr6:[0-9]+]] ptr6: ptr<f32> [storage=automatic] = read<ptr<f32>>(deref(ptr_offset<ptr<ptr<f32>>, subtract=false, element=ptr<f32>, overflow=ub>(array_decay<ptr<ptr<f32>>, length=Some(20)>(%[[VALUE_ptrs]]), const<i32>(6))));
// DEFAULT-NEXT:         let %[[VALUE_result6:[0-9]+]] result6: f32 [storage=automatic] = int_to_float<f32, reason=assign, exact=false, rounding=nearest_even, exceptions=observable>(const<i32>(0));
// DEFAULT-NEXT:         let %[[VALUE_ptr7:[0-9]+]] ptr7: ptr<f32> [storage=automatic] = read<ptr<f32>>(deref(ptr_offset<ptr<ptr<f32>>, subtract=false, element=ptr<f32>, overflow=ub>(array_decay<ptr<ptr<f32>>, length=Some(20)>(%[[VALUE_ptrs]]), const<i32>(7))));
// DEFAULT-NEXT:         let %[[VALUE_result7:[0-9]+]] result7: f32 [storage=automatic] = int_to_float<f32, reason=assign, exact=false, rounding=nearest_even, exceptions=observable>(const<i32>(0));
// DEFAULT-NEXT:         let %[[VALUE_ptr8:[0-9]+]] ptr8: ptr<f32> [storage=automatic] = read<ptr<f32>>(deref(ptr_offset<ptr<ptr<f32>>, subtract=false, element=ptr<f32>, overflow=ub>(array_decay<ptr<ptr<f32>>, length=Some(20)>(%[[VALUE_ptrs]]), const<i32>(8))));
// DEFAULT-NEXT:         let %[[VALUE_result8:[0-9]+]] result8: f32 [storage=automatic] = int_to_float<f32, reason=assign, exact=false, rounding=nearest_even, exceptions=observable>(const<i32>(0));
// DEFAULT-NEXT:         let %[[VALUE_ptr9:[0-9]+]] ptr9: ptr<f32> [storage=automatic] = read<ptr<f32>>(deref(ptr_offset<ptr<ptr<f32>>, subtract=false, element=ptr<f32>, overflow=ub>(array_decay<ptr<ptr<f32>>, length=Some(20)>(%[[VALUE_ptrs]]), const<i32>(9))));
// DEFAULT-NEXT:         let %[[VALUE_result9:[0-9]+]] result9: f32 [storage=automatic] = int_to_float<f32, reason=assign, exact=false, rounding=nearest_even, exceptions=observable>(const<i32>(0));
// DEFAULT-NEXT:         let %[[VALUE_ptr10:[0-9]+]] ptr10: ptr<f32> [storage=automatic] = read<ptr<f32>>(deref(ptr_offset<ptr<ptr<f32>>, subtract=false, element=ptr<f32>, overflow=ub>(array_decay<ptr<ptr<f32>>, length=Some(20)>(%[[VALUE_ptrs]]), const<i32>(10))));
// DEFAULT-NEXT:         let %[[VALUE_result10:[0-9]+]] result10: f32 [storage=automatic] = int_to_float<f32, reason=assign, exact=false, rounding=nearest_even, exceptions=observable>(const<i32>(0));
// DEFAULT-NEXT:         let %[[VALUE_ptr11:[0-9]+]] ptr11: ptr<f32> [storage=automatic] = read<ptr<f32>>(deref(ptr_offset<ptr<ptr<f32>>, subtract=false, element=ptr<f32>, overflow=ub>(array_decay<ptr<ptr<f32>>, length=Some(20)>(%[[VALUE_ptrs]]), const<i32>(11))));
// DEFAULT-NEXT:         let %[[VALUE_result11:[0-9]+]] result11: f32 [storage=automatic] = int_to_float<f32, reason=assign, exact=false, rounding=nearest_even, exceptions=observable>(const<i32>(0));
// DEFAULT-NEXT:         let %[[VALUE_ptr12:[0-9]+]] ptr12: ptr<f32> [storage=automatic] = read<ptr<f32>>(deref(ptr_offset<ptr<ptr<f32>>, subtract=false, element=ptr<f32>, overflow=ub>(array_decay<ptr<ptr<f32>>, length=Some(20)>(%[[VALUE_ptrs]]), const<i32>(12))));
// DEFAULT-NEXT:         let %[[VALUE_result12:[0-9]+]] result12: f32 [storage=automatic] = int_to_float<f32, reason=assign, exact=false, rounding=nearest_even, exceptions=observable>(const<i32>(0));
// DEFAULT-NEXT:         let %[[VALUE_ptr13:[0-9]+]] ptr13: ptr<f32> [storage=automatic] = read<ptr<f32>>(deref(ptr_offset<ptr<ptr<f32>>, subtract=false, element=ptr<f32>, overflow=ub>(array_decay<ptr<ptr<f32>>, length=Some(20)>(%[[VALUE_ptrs]]), const<i32>(13))));
// DEFAULT-NEXT:         let %[[VALUE_result13:[0-9]+]] result13: f32 [storage=automatic] = int_to_float<f32, reason=assign, exact=false, rounding=nearest_even, exceptions=observable>(const<i32>(0));
// DEFAULT-NEXT:         let %[[VALUE_ptr14:[0-9]+]] ptr14: ptr<f32> [storage=automatic] = read<ptr<f32>>(deref(ptr_offset<ptr<ptr<f32>>, subtract=false, element=ptr<f32>, overflow=ub>(array_decay<ptr<ptr<f32>>, length=Some(20)>(%[[VALUE_ptrs]]), const<i32>(14))));
// DEFAULT-NEXT:         let %[[VALUE_result14:[0-9]+]] result14: f32 [storage=automatic] = int_to_float<f32, reason=assign, exact=false, rounding=nearest_even, exceptions=observable>(const<i32>(0));
// DEFAULT-NEXT:         let %[[VALUE_ptr15:[0-9]+]] ptr15: ptr<f32> [storage=automatic] = read<ptr<f32>>(deref(ptr_offset<ptr<ptr<f32>>, subtract=false, element=ptr<f32>, overflow=ub>(array_decay<ptr<ptr<f32>>, length=Some(20)>(%[[VALUE_ptrs]]), const<i32>(15))));
// DEFAULT-NEXT:         let %[[VALUE_result15:[0-9]+]] result15: f32 [storage=automatic] = int_to_float<f32, reason=assign, exact=false, rounding=nearest_even, exceptions=observable>(const<i32>(0));
// DEFAULT-NEXT:         let %[[VALUE_ptr16:[0-9]+]] ptr16: ptr<f32> [storage=automatic] = read<ptr<f32>>(deref(ptr_offset<ptr<ptr<f32>>, subtract=false, element=ptr<f32>, overflow=ub>(array_decay<ptr<ptr<f32>>, length=Some(20)>(%[[VALUE_ptrs]]), const<i32>(16))));
// DEFAULT-NEXT:         let %[[VALUE_result16:[0-9]+]] result16: f32 [storage=automatic] = int_to_float<f32, reason=assign, exact=false, rounding=nearest_even, exceptions=observable>(const<i32>(0));
// DEFAULT-NEXT:         let %[[VALUE_ptr17:[0-9]+]] ptr17: ptr<f32> [storage=automatic] = read<ptr<f32>>(deref(ptr_offset<ptr<ptr<f32>>, subtract=false, element=ptr<f32>, overflow=ub>(array_decay<ptr<ptr<f32>>, length=Some(20)>(%[[VALUE_ptrs]]), const<i32>(17))));
// DEFAULT-NEXT:         let %[[VALUE_result17:[0-9]+]] result17: f32 [storage=automatic] = int_to_float<f32, reason=assign, exact=false, rounding=nearest_even, exceptions=observable>(const<i32>(0));
// DEFAULT-NEXT:         let %[[VALUE_ptr18:[0-9]+]] ptr18: ptr<f32> [storage=automatic] = read<ptr<f32>>(deref(ptr_offset<ptr<ptr<f32>>, subtract=false, element=ptr<f32>, overflow=ub>(array_decay<ptr<ptr<f32>>, length=Some(20)>(%[[VALUE_ptrs]]), const<i32>(18))));
// DEFAULT-NEXT:         let %[[VALUE_result18:[0-9]+]] result18: f32 [storage=automatic] = int_to_float<f32, reason=assign, exact=false, rounding=nearest_even, exceptions=observable>(const<i32>(0));
// DEFAULT-NEXT:         let %[[VALUE_ptr19:[0-9]+]] ptr19: ptr<f32> [storage=automatic] = read<ptr<f32>>(deref(ptr_offset<ptr<ptr<f32>>, subtract=false, element=ptr<f32>, overflow=ub>(array_decay<ptr<ptr<f32>>, length=Some(20)>(%[[VALUE_ptrs]]), const<i32>(19))));
// DEFAULT-NEXT:         let %[[VALUE_result19:[0-9]+]] result19: f32 [storage=automatic] = int_to_float<f32, reason=assign, exact=false, rounding=nearest_even, exceptions=observable>(const<i32>(0));
// DEFAULT-NEXT:         while %[[VALUE0:[0-9]+]] {
// DEFAULT-NEXT:             let %[[VALUE1:[0-9]+]]: i32 [synthetic] = read<i32>(%[[VALUE_n]]);
// DEFAULT-NEXT:             let %[[VALUE2:[0-9]+]]: i32 [synthetic] = sub<i32, overflow=ub>(read<i32>(%[[VALUE1]]), const<i32>(1));
// DEFAULT-NEXT:             write<i32>(%[[VALUE_n]], read<i32>(%[[VALUE2]]));
// DEFAULT-NEXT:             yield ne<i32>(read<i32>(%[[VALUE1]]), const<i32>(0));
// DEFAULT-NEXT:         }
// DEFAULT-NEXT:             update<f32, result=new>(%[[VALUE_result0]], add<f32, rounding=nearest_even, exceptions=observable, contract=fast>(old<f32>, read<f32>(deref(read<ptr<f32>>(%[[VALUE_ptr0]])))));
// DEFAULT-NEXT:             update<ptr<f32>, result=new>(%[[VALUE_ptr0]], ptr_offset<ptr<f32>, subtract=false, element=f32, overflow=ub>(old<ptr<f32>>, read<i32>(%[[VALUE_inc0]])));
// DEFAULT-NEXT:             update<f32, result=new>(%[[VALUE_result1]], add<f32, rounding=nearest_even, exceptions=observable, contract=fast>(old<f32>, read<f32>(deref(read<ptr<f32>>(%[[VALUE_ptr1]])))));
// DEFAULT-NEXT:             update<ptr<f32>, result=new>(%[[VALUE_ptr1]], ptr_offset<ptr<f32>, subtract=false, element=f32, overflow=ub>(old<ptr<f32>>, read<i32>(%[[VALUE_inc1]])));
// DEFAULT-NEXT:             update<f32, result=new>(%[[VALUE_result2]], add<f32, rounding=nearest_even, exceptions=observable, contract=fast>(old<f32>, read<f32>(deref(read<ptr<f32>>(%[[VALUE_ptr2]])))));
// DEFAULT-NEXT:             update<ptr<f32>, result=new>(%[[VALUE_ptr2]], ptr_offset<ptr<f32>, subtract=false, element=f32, overflow=ub>(old<ptr<f32>>, read<i32>(%[[VALUE_inc2]])));
// DEFAULT-NEXT:             update<f32, result=new>(%[[VALUE_result3]], add<f32, rounding=nearest_even, exceptions=observable, contract=fast>(old<f32>, read<f32>(deref(read<ptr<f32>>(%[[VALUE_ptr3]])))));
// DEFAULT-NEXT:             update<ptr<f32>, result=new>(%[[VALUE_ptr3]], ptr_offset<ptr<f32>, subtract=false, element=f32, overflow=ub>(old<ptr<f32>>, read<i32>(%[[VALUE_inc3]])));
// DEFAULT-NEXT:             update<f32, result=new>(%[[VALUE_result4]], add<f32, rounding=nearest_even, exceptions=observable, contract=fast>(old<f32>, read<f32>(deref(read<ptr<f32>>(%[[VALUE_ptr4]])))));
// DEFAULT-NEXT:             update<ptr<f32>, result=new>(%[[VALUE_ptr4]], ptr_offset<ptr<f32>, subtract=false, element=f32, overflow=ub>(old<ptr<f32>>, read<i32>(%[[VALUE_inc4]])));
// DEFAULT-NEXT:             update<f32, result=new>(%[[VALUE_result5]], add<f32, rounding=nearest_even, exceptions=observable, contract=fast>(old<f32>, read<f32>(deref(read<ptr<f32>>(%[[VALUE_ptr5]])))));
// DEFAULT-NEXT:             update<ptr<f32>, result=new>(%[[VALUE_ptr5]], ptr_offset<ptr<f32>, subtract=false, element=f32, overflow=ub>(old<ptr<f32>>, read<i32>(%[[VALUE_inc5]])));
// DEFAULT-NEXT:             update<f32, result=new>(%[[VALUE_result6]], add<f32, rounding=nearest_even, exceptions=observable, contract=fast>(old<f32>, read<f32>(deref(read<ptr<f32>>(%[[VALUE_ptr6]])))));
// DEFAULT-NEXT:             update<ptr<f32>, result=new>(%[[VALUE_ptr6]], ptr_offset<ptr<f32>, subtract=false, element=f32, overflow=ub>(old<ptr<f32>>, read<i32>(%[[VALUE_inc6]])));
// DEFAULT-NEXT:             update<f32, result=new>(%[[VALUE_result7]], add<f32, rounding=nearest_even, exceptions=observable, contract=fast>(old<f32>, read<f32>(deref(read<ptr<f32>>(%[[VALUE_ptr7]])))));
// DEFAULT-NEXT:             update<ptr<f32>, result=new>(%[[VALUE_ptr7]], ptr_offset<ptr<f32>, subtract=false, element=f32, overflow=ub>(old<ptr<f32>>, read<i32>(%[[VALUE_inc7]])));
// DEFAULT-NEXT:             update<f32, result=new>(%[[VALUE_result8]], add<f32, rounding=nearest_even, exceptions=observable, contract=fast>(old<f32>, read<f32>(deref(read<ptr<f32>>(%[[VALUE_ptr8]])))));
// DEFAULT-NEXT:             update<ptr<f32>, result=new>(%[[VALUE_ptr8]], ptr_offset<ptr<f32>, subtract=false, element=f32, overflow=ub>(old<ptr<f32>>, read<i32>(%[[VALUE_inc8]])));
// DEFAULT-NEXT:             update<f32, result=new>(%[[VALUE_result9]], add<f32, rounding=nearest_even, exceptions=observable, contract=fast>(old<f32>, read<f32>(deref(read<ptr<f32>>(%[[VALUE_ptr9]])))));
// DEFAULT-NEXT:             update<ptr<f32>, result=new>(%[[VALUE_ptr9]], ptr_offset<ptr<f32>, subtract=false, element=f32, overflow=ub>(old<ptr<f32>>, read<i32>(%[[VALUE_inc9]])));
// DEFAULT-NEXT:             update<f32, result=new>(%[[VALUE_result10]], add<f32, rounding=nearest_even, exceptions=observable, contract=fast>(old<f32>, read<f32>(deref(read<ptr<f32>>(%[[VALUE_ptr10]])))));
// DEFAULT-NEXT:             update<ptr<f32>, result=new>(%[[VALUE_ptr10]], ptr_offset<ptr<f32>, subtract=false, element=f32, overflow=ub>(old<ptr<f32>>, read<i32>(%[[VALUE_inc10]])));
// DEFAULT-NEXT:             update<f32, result=new>(%[[VALUE_result11]], add<f32, rounding=nearest_even, exceptions=observable, contract=fast>(old<f32>, read<f32>(deref(read<ptr<f32>>(%[[VALUE_ptr11]])))));
// DEFAULT-NEXT:             update<ptr<f32>, result=new>(%[[VALUE_ptr11]], ptr_offset<ptr<f32>, subtract=false, element=f32, overflow=ub>(old<ptr<f32>>, read<i32>(%[[VALUE_inc11]])));
// DEFAULT-NEXT:             update<f32, result=new>(%[[VALUE_result12]], add<f32, rounding=nearest_even, exceptions=observable, contract=fast>(old<f32>, read<f32>(deref(read<ptr<f32>>(%[[VALUE_ptr12]])))));
// DEFAULT-NEXT:             update<ptr<f32>, result=new>(%[[VALUE_ptr12]], ptr_offset<ptr<f32>, subtract=false, element=f32, overflow=ub>(old<ptr<f32>>, read<i32>(%[[VALUE_inc12]])));
// DEFAULT-NEXT:             update<f32, result=new>(%[[VALUE_result13]], add<f32, rounding=nearest_even, exceptions=observable, contract=fast>(old<f32>, read<f32>(deref(read<ptr<f32>>(%[[VALUE_ptr13]])))));
// DEFAULT-NEXT:             update<ptr<f32>, result=new>(%[[VALUE_ptr13]], ptr_offset<ptr<f32>, subtract=false, element=f32, overflow=ub>(old<ptr<f32>>, read<i32>(%[[VALUE_inc13]])));
// DEFAULT-NEXT:             update<f32, result=new>(%[[VALUE_result14]], add<f32, rounding=nearest_even, exceptions=observable, contract=fast>(old<f32>, read<f32>(deref(read<ptr<f32>>(%[[VALUE_ptr14]])))));
// DEFAULT-NEXT:             update<ptr<f32>, result=new>(%[[VALUE_ptr14]], ptr_offset<ptr<f32>, subtract=false, element=f32, overflow=ub>(old<ptr<f32>>, read<i32>(%[[VALUE_inc14]])));
// DEFAULT-NEXT:             update<f32, result=new>(%[[VALUE_result15]], add<f32, rounding=nearest_even, exceptions=observable, contract=fast>(old<f32>, read<f32>(deref(read<ptr<f32>>(%[[VALUE_ptr15]])))));
// DEFAULT-NEXT:             update<ptr<f32>, result=new>(%[[VALUE_ptr15]], ptr_offset<ptr<f32>, subtract=false, element=f32, overflow=ub>(old<ptr<f32>>, read<i32>(%[[VALUE_inc15]])));
// DEFAULT-NEXT:             update<f32, result=new>(%[[VALUE_result16]], add<f32, rounding=nearest_even, exceptions=observable, contract=fast>(old<f32>, read<f32>(deref(read<ptr<f32>>(%[[VALUE_ptr16]])))));
// DEFAULT-NEXT:             update<ptr<f32>, result=new>(%[[VALUE_ptr16]], ptr_offset<ptr<f32>, subtract=false, element=f32, overflow=ub>(old<ptr<f32>>, read<i32>(%[[VALUE_inc16]])));
// DEFAULT-NEXT:             update<f32, result=new>(%[[VALUE_result17]], add<f32, rounding=nearest_even, exceptions=observable, contract=fast>(old<f32>, read<f32>(deref(read<ptr<f32>>(%[[VALUE_ptr17]])))));
// DEFAULT-NEXT:             update<ptr<f32>, result=new>(%[[VALUE_ptr17]], ptr_offset<ptr<f32>, subtract=false, element=f32, overflow=ub>(old<ptr<f32>>, read<i32>(%[[VALUE_inc17]])));
// DEFAULT-NEXT:             update<f32, result=new>(%[[VALUE_result18]], add<f32, rounding=nearest_even, exceptions=observable, contract=fast>(old<f32>, read<f32>(deref(read<ptr<f32>>(%[[VALUE_ptr18]])))));
// DEFAULT-NEXT:             update<ptr<f32>, result=new>(%[[VALUE_ptr18]], ptr_offset<ptr<f32>, subtract=false, element=f32, overflow=ub>(old<ptr<f32>>, read<i32>(%[[VALUE_inc18]])));
// DEFAULT-NEXT:             update<f32, result=new>(%[[VALUE_result19]], add<f32, rounding=nearest_even, exceptions=observable, contract=fast>(old<f32>, read<f32>(deref(read<ptr<f32>>(%[[VALUE_ptr19]])))));
// DEFAULT-NEXT:             update<ptr<f32>, result=new>(%[[VALUE_ptr19]], ptr_offset<ptr<f32>, subtract=false, element=f32, overflow=ub>(old<ptr<f32>>, read<i32>(%[[VALUE_inc19]])));
// DEFAULT-NEXT:         write<f32>(deref(ptr_offset<ptr<f32>, subtract=false, element=f32, overflow=ub>(array_decay<ptr<f32>, length=Some(20)>(%[[VALUE_results]]), const<i32>(0))), read<f32>(%[[VALUE_result0]]));
// DEFAULT-NEXT:         write<f32>(deref(ptr_offset<ptr<f32>, subtract=false, element=f32, overflow=ub>(array_decay<ptr<f32>, length=Some(20)>(%[[VALUE_results]]), const<i32>(1))), read<f32>(%[[VALUE_result1]]));
// DEFAULT-NEXT:         write<f32>(deref(ptr_offset<ptr<f32>, subtract=false, element=f32, overflow=ub>(array_decay<ptr<f32>, length=Some(20)>(%[[VALUE_results]]), const<i32>(2))), read<f32>(%[[VALUE_result2]]));
// DEFAULT-NEXT:         write<f32>(deref(ptr_offset<ptr<f32>, subtract=false, element=f32, overflow=ub>(array_decay<ptr<f32>, length=Some(20)>(%[[VALUE_results]]), const<i32>(3))), read<f32>(%[[VALUE_result3]]));
// DEFAULT-NEXT:         write<f32>(deref(ptr_offset<ptr<f32>, subtract=false, element=f32, overflow=ub>(array_decay<ptr<f32>, length=Some(20)>(%[[VALUE_results]]), const<i32>(4))), read<f32>(%[[VALUE_result4]]));
// DEFAULT-NEXT:         write<f32>(deref(ptr_offset<ptr<f32>, subtract=false, element=f32, overflow=ub>(array_decay<ptr<f32>, length=Some(20)>(%[[VALUE_results]]), const<i32>(5))), read<f32>(%[[VALUE_result5]]));
// DEFAULT-NEXT:         write<f32>(deref(ptr_offset<ptr<f32>, subtract=false, element=f32, overflow=ub>(array_decay<ptr<f32>, length=Some(20)>(%[[VALUE_results]]), const<i32>(6))), read<f32>(%[[VALUE_result6]]));
// DEFAULT-NEXT:         write<f32>(deref(ptr_offset<ptr<f32>, subtract=false, element=f32, overflow=ub>(array_decay<ptr<f32>, length=Some(20)>(%[[VALUE_results]]), const<i32>(7))), read<f32>(%[[VALUE_result7]]));
// DEFAULT-NEXT:         write<f32>(deref(ptr_offset<ptr<f32>, subtract=false, element=f32, overflow=ub>(array_decay<ptr<f32>, length=Some(20)>(%[[VALUE_results]]), const<i32>(8))), read<f32>(%[[VALUE_result8]]));
// DEFAULT-NEXT:         write<f32>(deref(ptr_offset<ptr<f32>, subtract=false, element=f32, overflow=ub>(array_decay<ptr<f32>, length=Some(20)>(%[[VALUE_results]]), const<i32>(9))), read<f32>(%[[VALUE_result9]]));
// DEFAULT-NEXT:         write<f32>(deref(ptr_offset<ptr<f32>, subtract=false, element=f32, overflow=ub>(array_decay<ptr<f32>, length=Some(20)>(%[[VALUE_results]]), const<i32>(10))), read<f32>(%[[VALUE_result10]]));
// DEFAULT-NEXT:         write<f32>(deref(ptr_offset<ptr<f32>, subtract=false, element=f32, overflow=ub>(array_decay<ptr<f32>, length=Some(20)>(%[[VALUE_results]]), const<i32>(11))), read<f32>(%[[VALUE_result11]]));
// DEFAULT-NEXT:         write<f32>(deref(ptr_offset<ptr<f32>, subtract=false, element=f32, overflow=ub>(array_decay<ptr<f32>, length=Some(20)>(%[[VALUE_results]]), const<i32>(12))), read<f32>(%[[VALUE_result12]]));
// DEFAULT-NEXT:         write<f32>(deref(ptr_offset<ptr<f32>, subtract=false, element=f32, overflow=ub>(array_decay<ptr<f32>, length=Some(20)>(%[[VALUE_results]]), const<i32>(13))), read<f32>(%[[VALUE_result13]]));
// DEFAULT-NEXT:         write<f32>(deref(ptr_offset<ptr<f32>, subtract=false, element=f32, overflow=ub>(array_decay<ptr<f32>, length=Some(20)>(%[[VALUE_results]]), const<i32>(14))), read<f32>(%[[VALUE_result14]]));
// DEFAULT-NEXT:         write<f32>(deref(ptr_offset<ptr<f32>, subtract=false, element=f32, overflow=ub>(array_decay<ptr<f32>, length=Some(20)>(%[[VALUE_results]]), const<i32>(15))), read<f32>(%[[VALUE_result15]]));
// DEFAULT-NEXT:         write<f32>(deref(ptr_offset<ptr<f32>, subtract=false, element=f32, overflow=ub>(array_decay<ptr<f32>, length=Some(20)>(%[[VALUE_results]]), const<i32>(16))), read<f32>(%[[VALUE_result16]]));
// DEFAULT-NEXT:         write<f32>(deref(ptr_offset<ptr<f32>, subtract=false, element=f32, overflow=ub>(array_decay<ptr<f32>, length=Some(20)>(%[[VALUE_results]]), const<i32>(17))), read<f32>(%[[VALUE_result17]]));
// DEFAULT-NEXT:         write<f32>(deref(ptr_offset<ptr<f32>, subtract=false, element=f32, overflow=ub>(array_decay<ptr<f32>, length=Some(20)>(%[[VALUE_results]]), const<i32>(18))), read<f32>(%[[VALUE_result18]]));
// DEFAULT-NEXT:         write<f32>(deref(ptr_offset<ptr<f32>, subtract=false, element=f32, overflow=ub>(array_decay<ptr<f32>, length=Some(20)>(%[[VALUE_results]]), const<i32>(19))), read<f32>(%[[VALUE_result19]]));
// DEFAULT-NEXT:         call<void, signature=fn(@type[[TYPE_big]]) -> void, abi=sysv64(native_c) -> void>(%[[VALUE_bar]], copy<@type[[TYPE_big]], reason=arg>(read<@type[[TYPE_big]]>(%[[VALUE_b_2]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_main:[0-9]+]] @main() -> i32 [linkage=external] [fallthrough=ret_zero] {
// DEFAULT-NEXT:         let %[[VALUE_i:[0-9]+]] i: i32 [storage=automatic];
// DEFAULT-NEXT:         for %[[VALUE3:[0-9]+]]
// DEFAULT-NEXT:             init:
// DEFAULT-NEXT:                 write<i32>(%[[VALUE_i]], const<i32>(0));
// DEFAULT-NEXT:             condition: lt<i32>(read<i32>(%[[VALUE_i]]), const<i32>(20))
// DEFAULT-NEXT:             increment: {
// DEFAULT-NEXT:                 update<i32, result=new>(%[[VALUE_i]], add<i32, overflow=ub>(old<i32>, const<i32>(1)));
// DEFAULT-NEXT:                 yield void;
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:             body:
// DEFAULT-NEXT:                 write<ptr<f32>>(deref(ptr_offset<ptr<ptr<f32>>, subtract=false, element=ptr<f32>, overflow=ub>(array_decay<ptr<ptr<f32>>, length=Some(20)>(%[[VALUE_ptrs]]), read<i32>(%[[VALUE_i]]))), ptr_offset<ptr<f32>, subtract=false, element=f32, overflow=ub>(array_decay<ptr<f32>, length=Some(80)>(%[[VALUE_input]]), read<i32>(%[[VALUE_i]])));
// DEFAULT-NEXT:                 write<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(array_decay<ptr<i32>, length=Some(20)>(%[[VALUE_incs]]), read<i32>(%[[VALUE_i]]))), read<i32>(%[[VALUE_i]]));
// DEFAULT-NEXT:         for %[[VALUE4:[0-9]+]]
// DEFAULT-NEXT:             init:
// DEFAULT-NEXT:                 write<i32>(%[[VALUE_i]], const<i32>(0));
// DEFAULT-NEXT:             condition: lt<i32>(read<i32>(%[[VALUE_i]]), mul<i32, overflow=ub>(const<i32>(4), const<i32>(20)))
// DEFAULT-NEXT:             increment: {
// DEFAULT-NEXT:                 update<i32, result=new>(%[[VALUE_i]], add<i32, overflow=ub>(old<i32>, const<i32>(1)));
// DEFAULT-NEXT:                 yield void;
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:             body:
// DEFAULT-NEXT:                 write<f32>(deref(ptr_offset<ptr<f32>, subtract=false, element=f32, overflow=ub>(array_decay<ptr<f32>, length=Some(80)>(%[[VALUE_input]]), read<i32>(%[[VALUE_i]]))), int_to_float<f32, reason=assign, exact=false, rounding=nearest_even, exceptions=observable>(read<i32>(%[[VALUE_i]])));
// DEFAULT-NEXT:         call<void, signature=fn(i32) -> void>(%[[VALUE_foo]], const<i32>(4));
// DEFAULT-NEXT:         for %[[VALUE5:[0-9]+]]
// DEFAULT-NEXT:             init:
// DEFAULT-NEXT:                 write<i32>(%[[VALUE_i]], const<i32>(0));
// DEFAULT-NEXT:             condition: lt<i32>(read<i32>(%[[VALUE_i]]), const<i32>(20))
// DEFAULT-NEXT:             increment: {
// DEFAULT-NEXT:                 update<i32, result=new>(%[[VALUE_i]], add<i32, overflow=ub>(old<i32>, const<i32>(1)));
// DEFAULT-NEXT:                 yield void;
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:             body:
// DEFAULT-NEXT:                 if ne<f32, exceptions=observable>(read<f32>(deref(ptr_offset<ptr<f32>, subtract=false, element=f32, overflow=ub>(array_decay<ptr<f32>, length=Some(20)>(%[[VALUE_results]]), read<i32>(%[[VALUE_i]])))), int_to_float<f32, reason=usual_arith, exact=false, rounding=nearest_even, exceptions=observable>(div<i32, by_zero=ub, min_by_neg_one=ub>(mul<i32, overflow=ub>(mul<i32, overflow=ub>(read<i32>(%[[VALUE_i]]), const<i32>(4)), add<i32, overflow=ub>(const<i32>(4), const<i32>(1))), const<i32>(2))))
// DEFAULT-NEXT:                     return const<i32>(1);
// DEFAULT-NEXT:         return const<i32>(0);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
