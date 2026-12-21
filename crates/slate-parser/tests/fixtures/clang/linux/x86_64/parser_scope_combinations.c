typedef int T;

int object_sizeof(void) {
  int result = 0;
  {
    int T = 2;
    result += sizeof(T);
    {
      typedef int T;
      result += sizeof(T);
    }
    result += sizeof(T);
  }
  return result + sizeof(T);
}

int object_cast(void) {
  int result = 0;
  {
    int T = 2;
    result += (T) + 1;
    {
      typedef int T;
      result += (T) + 1;
    }
    result += (T) + 1;
  }
  return result + (T) + 1;
}

int object_generic(void) {
  int result = 0;
  {
    int T = 2;
    result += _Generic((T) + 1, int: 1, default: 0);
    {
      typedef int T;
      result += _Generic((T) + 1, int: 1, default: 0);
    }
    result += _Generic((T) + 1, int: 1, default: 0);
  }
  return result + _Generic((T) + 1, int: 1, default: 0);
}

int object_bound(void) {
  int result = 0;
  {
    int T = 2;
    result += sizeof(int[(T) + 1]);
    {
      typedef int T;
      result += sizeof(int[(T) + 1]);
    }
    result += sizeof(int[(T) + 1]);
  }
  return result + sizeof(int[(T) + 1]);
}

int enumerator_sizeof(void) {
  int result = 0;
  {
    enum { T = 2 };
    result += sizeof(T);
    {
      typedef int T;
      result += sizeof(T);
    }
    result += sizeof(T);
  }
  return result + sizeof(T);
}

int enumerator_cast(void) {
  int result = 0;
  {
    enum { T = 2 };
    result += (T) + 1;
    {
      typedef int T;
      result += (T) + 1;
    }
    result += (T) + 1;
  }
  return result + (T) + 1;
}

int enumerator_generic(void) {
  int result = 0;
  {
    enum { T = 2 };
    result += _Generic((T) + 1, int: 1, default: 0);
    {
      typedef int T;
      result += _Generic((T) + 1, int: 1, default: 0);
    }
    result += _Generic((T) + 1, int: 1, default: 0);
  }
  return result + _Generic((T) + 1, int: 1, default: 0);
}

int enumerator_bound(void) {
  int result = 0;
  {
    enum { T = 2 };
    result += sizeof(int[(T) + 1]);
    {
      typedef int T;
      result += sizeof(int[(T) + 1]);
    }
    result += sizeof(int[(T) + 1]);
  }
  return result + sizeof(int[(T) + 1]);
}

int typedef_sizeof(void) {
  int result = 0;
  {
    typedef long T;
    result += sizeof(T);
    {
      typedef int T;
      result += sizeof(T);
    }
    result += sizeof(T);
  }
  return result + sizeof(T);
}

int typedef_cast(void) {
  int result = 0;
  {
    typedef long T;
    result += (T) + 1;
    {
      typedef int T;
      result += (T) + 1;
    }
    result += (T) + 1;
  }
  return result + (T) + 1;
}

int typedef_generic(void) {
  int result = 0;
  {
    typedef long T;
    result += _Generic((T) + 1, int: 1, default: 0);
    {
      typedef int T;
      result += _Generic((T) + 1, int: 1, default: 0);
    }
    result += _Generic((T) + 1, int: 1, default: 0);
  }
  return result + _Generic((T) + 1, int: 1, default: 0);
}

int typedef_bound(void) {
  int result = 0;
  {
    typedef long T;
    result += sizeof(int[(T) + 1]);
    {
      typedef int T;
      result += sizeof(int[(T) + 1]);
    }
    result += sizeof(int[(T) + 1]);
  }
  return result + sizeof(int[(T) + 1]);
}

int loop_sizeof(void) {
  for (int T = 2, value = sizeof(T); sizeof(T); T += sizeof(T))
    value += sizeof(T);
  return sizeof(T);
}

int parameter_sizeof(int T, int a[sizeof(T)]);
int nested_sizeof(int (*callback)(int T, int a[sizeof(T)]), int b[sizeof(T)]);

int loop_cast(void) {
  for (int T = 2, value = (T) + 1; (T) + 1; T += (T) + 1)
    value += (T) + 1;
  return (T) + 1;
}

int parameter_cast(int T, int a[(T) + 1]);
int nested_cast(int (*callback)(int T, int a[(T) + 1]), int b[(T) + 1]);

int loop_generic(void) {
  for (int T = 2, value = _Generic((T) + 1, int: 1, default: 0); _Generic((T) + 1, int: 1, default: 0); T += _Generic((T) + 1, int: 1, default: 0))
    value += _Generic((T) + 1, int: 1, default: 0);
  return _Generic((T) + 1, int: 1, default: 0);
}

int parameter_generic(int T, int a[_Generic((T) + 1, int: 1, default: 0)]);
int nested_generic(int (*callback)(int T, int a[_Generic((T) + 1, int: 1, default: 0)]), int b[_Generic((T) + 1, int: 1, default: 0)]);

int loop_bound(void) {
  for (int T = 2, value = sizeof(int[(T) + 1]); sizeof(int[(T) + 1]); T += sizeof(int[(T) + 1]))
    value += sizeof(int[(T) + 1]);
  return sizeof(int[(T) + 1]);
}

int parameter_bound(int T, int a[sizeof(int[(T) + 1])]);
int nested_bound(int (*callback)(int T, int a[sizeof(int[(T) + 1])]), int b[sizeof(int[(T) + 1])]);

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
// DEFAULT-NEXT:     atomic_layout = promote;
// DEFAULT-NEXT:     type @type[[TYPE_T:[0-9]+]] T = i32;
// DEFAULT-NEXT:     type @type[[TYPE_T_2:[0-9]+]] T = i32;
// DEFAULT-NEXT:     type @type[[TYPE_T_3:[0-9]+]] T = i32;
// DEFAULT-NEXT:     type @type[[TYPE_T_4:[0-9]+]] T = i32;
// DEFAULT-NEXT:     type @type[[TYPE_T_5:[0-9]+]] T = i32;
// DEFAULT-NEXT:     type @type[[TYPE0:[0-9]+]] = enum : u32 {
// DEFAULT-NEXT:         %[[VALUE_T:[0-9]+]] T = const<i32>(2);
// DEFAULT-NEXT:     } [size=4, align=4];
// DEFAULT-NEXT:     type @type[[TYPE_T_6:[0-9]+]] T = i32;
// DEFAULT-NEXT:     type @type[[TYPE1:[0-9]+]] = enum : u32 {
// DEFAULT-NEXT:         %[[VALUE_T_2:[0-9]+]] T = const<i32>(2);
// DEFAULT-NEXT:     } [size=4, align=4];
// DEFAULT-NEXT:     type @type[[TYPE_T_7:[0-9]+]] T = i32;
// DEFAULT-NEXT:     type @type[[TYPE2:[0-9]+]] = enum : u32 {
// DEFAULT-NEXT:         %[[VALUE_T_3:[0-9]+]] T = const<i32>(2);
// DEFAULT-NEXT:     } [size=4, align=4];
// DEFAULT-NEXT:     type @type[[TYPE_T_8:[0-9]+]] T = i32;
// DEFAULT-NEXT:     type @type[[TYPE3:[0-9]+]] = enum : u32 {
// DEFAULT-NEXT:         %[[VALUE_T_4:[0-9]+]] T = const<i32>(2);
// DEFAULT-NEXT:     } [size=4, align=4];
// DEFAULT-NEXT:     type @type[[TYPE_T_9:[0-9]+]] T = i32;
// DEFAULT-NEXT:     type @type[[TYPE_T_10:[0-9]+]] T = i64;
// DEFAULT-NEXT:     type @type[[TYPE_T_11:[0-9]+]] T = i32;
// DEFAULT-NEXT:     type @type[[TYPE_T_12:[0-9]+]] T = i64;
// DEFAULT-NEXT:     type @type[[TYPE_T_13:[0-9]+]] T = i32;
// DEFAULT-NEXT:     type @type[[TYPE_T_14:[0-9]+]] T = i64;
// DEFAULT-NEXT:     type @type[[TYPE_T_15:[0-9]+]] T = i32;
// DEFAULT-NEXT:     type @type[[TYPE_T_16:[0-9]+]] T = i64;
// DEFAULT-NEXT:     type @type[[TYPE_T_17:[0-9]+]] T = i32;
// DEFAULT-NEXT:     fn %[[VALUE_object_sizeof:[0-9]+]] @object_sizeof() -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         let %[[VALUE_result:[0-9]+]] result: i32 [storage=automatic] = const<i32>(0);
// DEFAULT-NEXT:         {
// DEFAULT-NEXT:             let %[[VALUE_T_5:[0-9]+]] T: i32 [storage=automatic] = const<i32>(2);
// DEFAULT-NEXT:             update<i32, result=new>(%[[VALUE_result]], reinterpret<i32, reason=assign, fits=unknown>(truncate<u32, reason=assign, fits=unknown>(add<u64, overflow=wrap>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(old<i32>)) [c="__size_t"], size_of<u64, i32>(4) [c="__size_t"]))));
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 update<i32, result=new>(%[[VALUE_result]], reinterpret<i32, reason=assign, fits=unknown>(truncate<u32, reason=assign, fits=unknown>(add<u64, overflow=wrap>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(old<i32>)) [c="__size_t"], size_of<u64, i32>(4) [c="__size_t"]))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:             update<i32, result=new>(%[[VALUE_result]], reinterpret<i32, reason=assign, fits=unknown>(truncate<u32, reason=assign, fits=unknown>(add<u64, overflow=wrap>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(old<i32>)) [c="__size_t"], size_of<u64, i32>(4) [c="__size_t"]))));
// DEFAULT-NEXT:         }
// DEFAULT-NEXT:         return reinterpret<i32, reason=return, fits=unknown>(truncate<u32, reason=return, fits=unknown>(add<u64, overflow=wrap>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(read<i32>(%[[VALUE_result]]))) [c="__size_t"], size_of<u64, i32>(4) [c="__size_t"]) [c="__size_t"]));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_object_cast:[0-9]+]] @object_cast() -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         let %[[VALUE_result_2:[0-9]+]] result: i32 [storage=automatic] = const<i32>(0);
// DEFAULT-NEXT:         {
// DEFAULT-NEXT:             let %[[VALUE_T_6:[0-9]+]] T: i32 [storage=automatic] = const<i32>(2);
// DEFAULT-NEXT:             update<i32, result=new>(%[[VALUE_result_2]], add<i32, overflow=ub>(old<i32>, add<i32, overflow=ub>(read<i32>(%[[VALUE_T_6]]), const<i32>(1))));
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 update<i32, result=new>(%[[VALUE_result_2]], add<i32, overflow=ub>(old<i32>, reinterpret<i32, reason=usual_arith>(reinterpret<i32, reason=explicit>(const<i32>(1)) [c="T"])));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:             update<i32, result=new>(%[[VALUE_result_2]], add<i32, overflow=ub>(old<i32>, add<i32, overflow=ub>(read<i32>(%[[VALUE_T_6]]), const<i32>(1))));
// DEFAULT-NEXT:         }
// DEFAULT-NEXT:         return add<i32, overflow=ub>(read<i32>(%[[VALUE_result_2]]), reinterpret<i32, reason=usual_arith>(reinterpret<i32, reason=explicit>(const<i32>(1)) [c="T"]));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_object_generic:[0-9]+]] @object_generic() -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         let %[[VALUE_result_3:[0-9]+]] result: i32 [storage=automatic] = const<i32>(0);
// DEFAULT-NEXT:         {
// DEFAULT-NEXT:             let %[[VALUE_T_7:[0-9]+]] T: i32 [storage=automatic] = const<i32>(2);
// DEFAULT-NEXT:             update<i32, result=new>(%[[VALUE_result_3]], add<i32, overflow=ub>(old<i32>, const<i32>(1)));
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 update<i32, result=new>(%[[VALUE_result_3]], add<i32, overflow=ub>(old<i32>, const<i32>(1)));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:             update<i32, result=new>(%[[VALUE_result_3]], add<i32, overflow=ub>(old<i32>, const<i32>(1)));
// DEFAULT-NEXT:         }
// DEFAULT-NEXT:         return add<i32, overflow=ub>(read<i32>(%[[VALUE_result_3]]), const<i32>(1));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_object_bound:[0-9]+]] @object_bound() -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         let %[[VALUE_result_4:[0-9]+]] result: i32 [storage=automatic] = const<i32>(0);
// DEFAULT-NEXT:         {
// DEFAULT-NEXT:             let %[[VALUE_T_8:[0-9]+]] T: i32 [storage=automatic] = const<i32>(2);
// DEFAULT-NEXT:             let %[[VALUE0:[0-9]+]]: u64 [synthetic] = reinterpret<u64, reason=assign, fits=unknown>(widen<i64, reason=assign>(add<i32, overflow=ub>(read<i32>(%[[VALUE_T_8]]), const<i32>(1)))) [c="__size_t"];
// DEFAULT-NEXT:             let %[[VALUE1:[0-9]+]]: u64 [synthetic] = mul<u64, overflow=wrap>(read<u64>(%[[VALUE0]]) [c="__size_t"], const<u64>(4) [c="__size_t"]);
// DEFAULT-NEXT:             update<i32, result=new>(%[[VALUE_result_4]], reinterpret<i32, reason=assign, fits=unknown>(truncate<u32, reason=assign, fits=unknown>(add<u64, overflow=wrap>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(old<i32>)) [c="__size_t"], read<u64>(%[[VALUE1]]) [c="__size_t"]))));
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 update<i32, result=new>(%[[VALUE_result_4]], reinterpret<i32, reason=assign, fits=unknown>(truncate<u32, reason=assign, fits=unknown>(add<u64, overflow=wrap>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(old<i32>)) [c="__size_t"], size_of<u64, array<i32, 1>>(4) [c="__size_t"]))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:             let %[[VALUE2:[0-9]+]]: u64 [synthetic] = reinterpret<u64, reason=assign, fits=unknown>(widen<i64, reason=assign>(add<i32, overflow=ub>(read<i32>(%[[VALUE_T_8]]), const<i32>(1)))) [c="__size_t"];
// DEFAULT-NEXT:             let %[[VALUE3:[0-9]+]]: u64 [synthetic] = mul<u64, overflow=wrap>(read<u64>(%[[VALUE2]]) [c="__size_t"], const<u64>(4) [c="__size_t"]);
// DEFAULT-NEXT:             update<i32, result=new>(%[[VALUE_result_4]], reinterpret<i32, reason=assign, fits=unknown>(truncate<u32, reason=assign, fits=unknown>(add<u64, overflow=wrap>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(old<i32>)) [c="__size_t"], read<u64>(%[[VALUE3]]) [c="__size_t"]))));
// DEFAULT-NEXT:         }
// DEFAULT-NEXT:         return reinterpret<i32, reason=return, fits=unknown>(truncate<u32, reason=return, fits=unknown>(add<u64, overflow=wrap>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(read<i32>(%[[VALUE_result_4]]))) [c="__size_t"], size_of<u64, array<i32, 1>>(4) [c="__size_t"]) [c="__size_t"]));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_enumerator_sizeof:[0-9]+]] @enumerator_sizeof() -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         let %[[VALUE_result_5:[0-9]+]] result: i32 [storage=automatic] = const<i32>(0);
// DEFAULT-NEXT:         {
// DEFAULT-NEXT:             update<i32, result=new>(%[[VALUE_result_5]], reinterpret<i32, reason=assign, fits=unknown>(truncate<u32, reason=assign, fits=unknown>(add<u64, overflow=wrap>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(old<i32>)) [c="__size_t"], size_of<u64, i32>(4) [c="__size_t"]))));
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 update<i32, result=new>(%[[VALUE_result_5]], reinterpret<i32, reason=assign, fits=unknown>(truncate<u32, reason=assign, fits=unknown>(add<u64, overflow=wrap>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(old<i32>)) [c="__size_t"], size_of<u64, i32>(4) [c="__size_t"]))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:             update<i32, result=new>(%[[VALUE_result_5]], reinterpret<i32, reason=assign, fits=unknown>(truncate<u32, reason=assign, fits=unknown>(add<u64, overflow=wrap>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(old<i32>)) [c="__size_t"], size_of<u64, i32>(4) [c="__size_t"]))));
// DEFAULT-NEXT:         }
// DEFAULT-NEXT:         return reinterpret<i32, reason=return, fits=unknown>(truncate<u32, reason=return, fits=unknown>(add<u64, overflow=wrap>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(read<i32>(%[[VALUE_result_5]]))) [c="__size_t"], size_of<u64, i32>(4) [c="__size_t"]) [c="__size_t"]));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_enumerator_cast:[0-9]+]] @enumerator_cast() -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         let %[[VALUE_result_6:[0-9]+]] result: i32 [storage=automatic] = const<i32>(0);
// DEFAULT-NEXT:         {
// DEFAULT-NEXT:             update<i32, result=new>(%[[VALUE_result_6]], add<i32, overflow=ub>(old<i32>, add<i32, overflow=ub>(const<i32>(2), const<i32>(1))));
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 update<i32, result=new>(%[[VALUE_result_6]], add<i32, overflow=ub>(old<i32>, reinterpret<i32, reason=usual_arith>(reinterpret<i32, reason=explicit>(const<i32>(1)) [c="T"])));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:             update<i32, result=new>(%[[VALUE_result_6]], add<i32, overflow=ub>(old<i32>, add<i32, overflow=ub>(const<i32>(2), const<i32>(1))));
// DEFAULT-NEXT:         }
// DEFAULT-NEXT:         return add<i32, overflow=ub>(read<i32>(%[[VALUE_result_6]]), reinterpret<i32, reason=usual_arith>(reinterpret<i32, reason=explicit>(const<i32>(1)) [c="T"]));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_enumerator_generic:[0-9]+]] @enumerator_generic() -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         let %[[VALUE_result_7:[0-9]+]] result: i32 [storage=automatic] = const<i32>(0);
// DEFAULT-NEXT:         {
// DEFAULT-NEXT:             update<i32, result=new>(%[[VALUE_result_7]], add<i32, overflow=ub>(old<i32>, const<i32>(1)));
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 update<i32, result=new>(%[[VALUE_result_7]], add<i32, overflow=ub>(old<i32>, const<i32>(1)));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:             update<i32, result=new>(%[[VALUE_result_7]], add<i32, overflow=ub>(old<i32>, const<i32>(1)));
// DEFAULT-NEXT:         }
// DEFAULT-NEXT:         return add<i32, overflow=ub>(read<i32>(%[[VALUE_result_7]]), const<i32>(1));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_enumerator_bound:[0-9]+]] @enumerator_bound() -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         let %[[VALUE_result_8:[0-9]+]] result: i32 [storage=automatic] = const<i32>(0);
// DEFAULT-NEXT:         {
// DEFAULT-NEXT:             update<i32, result=new>(%[[VALUE_result_8]], reinterpret<i32, reason=assign, fits=unknown>(truncate<u32, reason=assign, fits=unknown>(add<u64, overflow=wrap>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(old<i32>)) [c="__size_t"], size_of<u64, array<i32, 3>>(12) [c="__size_t"]))));
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 update<i32, result=new>(%[[VALUE_result_8]], reinterpret<i32, reason=assign, fits=unknown>(truncate<u32, reason=assign, fits=unknown>(add<u64, overflow=wrap>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(old<i32>)) [c="__size_t"], size_of<u64, array<i32, 1>>(4) [c="__size_t"]))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:             update<i32, result=new>(%[[VALUE_result_8]], reinterpret<i32, reason=assign, fits=unknown>(truncate<u32, reason=assign, fits=unknown>(add<u64, overflow=wrap>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(old<i32>)) [c="__size_t"], size_of<u64, array<i32, 3>>(12) [c="__size_t"]))));
// DEFAULT-NEXT:         }
// DEFAULT-NEXT:         return reinterpret<i32, reason=return, fits=unknown>(truncate<u32, reason=return, fits=unknown>(add<u64, overflow=wrap>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(read<i32>(%[[VALUE_result_8]]))) [c="__size_t"], size_of<u64, array<i32, 1>>(4) [c="__size_t"]) [c="__size_t"]));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_typedef_sizeof:[0-9]+]] @typedef_sizeof() -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         let %[[VALUE_result_9:[0-9]+]] result: i32 [storage=automatic] = const<i32>(0);
// DEFAULT-NEXT:         {
// DEFAULT-NEXT:             update<i32, result=new>(%[[VALUE_result_9]], reinterpret<i32, reason=assign, fits=unknown>(truncate<u32, reason=assign, fits=unknown>(add<u64, overflow=wrap>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(old<i32>)) [c="__size_t"], size_of<u64, i64>(8) [c="__size_t"]))));
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 update<i32, result=new>(%[[VALUE_result_9]], reinterpret<i32, reason=assign, fits=unknown>(truncate<u32, reason=assign, fits=unknown>(add<u64, overflow=wrap>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(old<i32>)) [c="__size_t"], size_of<u64, i32>(4) [c="__size_t"]))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:             update<i32, result=new>(%[[VALUE_result_9]], reinterpret<i32, reason=assign, fits=unknown>(truncate<u32, reason=assign, fits=unknown>(add<u64, overflow=wrap>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(old<i32>)) [c="__size_t"], size_of<u64, i64>(8) [c="__size_t"]))));
// DEFAULT-NEXT:         }
// DEFAULT-NEXT:         return reinterpret<i32, reason=return, fits=unknown>(truncate<u32, reason=return, fits=unknown>(add<u64, overflow=wrap>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(read<i32>(%[[VALUE_result_9]]))) [c="__size_t"], size_of<u64, i32>(4) [c="__size_t"]) [c="__size_t"]));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_typedef_cast:[0-9]+]] @typedef_cast() -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         let %[[VALUE_result_10:[0-9]+]] result: i32 [storage=automatic] = const<i32>(0);
// DEFAULT-NEXT:         {
// DEFAULT-NEXT:             update<i32, result=new>(%[[VALUE_result_10]], truncate<i32, reason=assign, fits=unknown>(add<i64, overflow=ub>(widen<i64, reason=usual_arith>(old<i32>) [c="T"], widen<i64, reason=explicit>(const<i32>(1)) [c="T"])));
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 update<i32, result=new>(%[[VALUE_result_10]], add<i32, overflow=ub>(old<i32>, reinterpret<i32, reason=usual_arith>(reinterpret<i32, reason=explicit>(const<i32>(1)) [c="T"])));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:             update<i32, result=new>(%[[VALUE_result_10]], truncate<i32, reason=assign, fits=unknown>(add<i64, overflow=ub>(widen<i64, reason=usual_arith>(old<i32>) [c="T"], widen<i64, reason=explicit>(const<i32>(1)) [c="T"])));
// DEFAULT-NEXT:         }
// DEFAULT-NEXT:         return add<i32, overflow=ub>(read<i32>(%[[VALUE_result_10]]), reinterpret<i32, reason=usual_arith>(reinterpret<i32, reason=explicit>(const<i32>(1)) [c="T"]));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_typedef_generic:[0-9]+]] @typedef_generic() -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         let %[[VALUE_result_11:[0-9]+]] result: i32 [storage=automatic] = const<i32>(0);
// DEFAULT-NEXT:         {
// DEFAULT-NEXT:             update<i32, result=new>(%[[VALUE_result_11]], add<i32, overflow=ub>(old<i32>, const<i32>(0)));
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 update<i32, result=new>(%[[VALUE_result_11]], add<i32, overflow=ub>(old<i32>, const<i32>(1)));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:             update<i32, result=new>(%[[VALUE_result_11]], add<i32, overflow=ub>(old<i32>, const<i32>(0)));
// DEFAULT-NEXT:         }
// DEFAULT-NEXT:         return add<i32, overflow=ub>(read<i32>(%[[VALUE_result_11]]), const<i32>(1));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_typedef_bound:[0-9]+]] @typedef_bound() -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         let %[[VALUE_result_12:[0-9]+]] result: i32 [storage=automatic] = const<i32>(0);
// DEFAULT-NEXT:         {
// DEFAULT-NEXT:             update<i32, result=new>(%[[VALUE_result_12]], reinterpret<i32, reason=assign, fits=unknown>(truncate<u32, reason=assign, fits=unknown>(add<u64, overflow=wrap>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(old<i32>)) [c="__size_t"], size_of<u64, array<i32, 1>>(4) [c="__size_t"]))));
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 update<i32, result=new>(%[[VALUE_result_12]], reinterpret<i32, reason=assign, fits=unknown>(truncate<u32, reason=assign, fits=unknown>(add<u64, overflow=wrap>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(old<i32>)) [c="__size_t"], size_of<u64, array<i32, 1>>(4) [c="__size_t"]))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:             update<i32, result=new>(%[[VALUE_result_12]], reinterpret<i32, reason=assign, fits=unknown>(truncate<u32, reason=assign, fits=unknown>(add<u64, overflow=wrap>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(old<i32>)) [c="__size_t"], size_of<u64, array<i32, 1>>(4) [c="__size_t"]))));
// DEFAULT-NEXT:         }
// DEFAULT-NEXT:         return reinterpret<i32, reason=return, fits=unknown>(truncate<u32, reason=return, fits=unknown>(add<u64, overflow=wrap>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(read<i32>(%[[VALUE_result_12]]))) [c="__size_t"], size_of<u64, array<i32, 1>>(4) [c="__size_t"]) [c="__size_t"]));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_loop_sizeof:[0-9]+]] @loop_sizeof() -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         for %[[VALUE4:[0-9]+]]
// DEFAULT-NEXT:             init:
// DEFAULT-NEXT:                 let %[[VALUE_T_9:[0-9]+]] T: i32 [storage=automatic] = const<i32>(2);
// DEFAULT-NEXT:                 let %[[VALUE_value:[0-9]+]] value: i32 [storage=automatic] = reinterpret<i32, reason=assign, fits=unknown>(truncate<u32, reason=assign, fits=always>(size_of<u64, i32>(4) [c="__size_t"]));
// DEFAULT-NEXT:             condition: ne<u64>(size_of<u64, i32>(4) [c="__size_t"], const<u64>(0))
// DEFAULT-NEXT:             increment: {
// DEFAULT-NEXT:                 update<i32, result=new>(%[[VALUE_T_9]], reinterpret<i32, reason=assign, fits=unknown>(truncate<u32, reason=assign, fits=unknown>(add<u64, overflow=wrap>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(old<i32>)) [c="__size_t"], size_of<u64, i32>(4) [c="__size_t"]))));
// DEFAULT-NEXT:                 yield void;
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:             body:
// DEFAULT-NEXT:                 update<i32, result=new>(%[[VALUE_value]], reinterpret<i32, reason=assign, fits=unknown>(truncate<u32, reason=assign, fits=unknown>(add<u64, overflow=wrap>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(old<i32>)) [c="__size_t"], size_of<u64, i32>(4) [c="__size_t"]))));
// DEFAULT-NEXT:         return reinterpret<i32, reason=return, fits=unknown>(truncate<u32, reason=return, fits=always>(size_of<u64, i32>(4) [c="__size_t"]));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_parameter_sizeof:[0-9]+]] @parameter_sizeof(%[[VALUE_T_10:[0-9]+]] T: i32, %[[VALUE_a:[0-9]+]] a: ptr<i32> [array=4]) -> i32 [linkage=external] [c="int(int, int[4])"];
// DEFAULT-NEXT:     fn %[[VALUE_nested_sizeof:[0-9]+]] @nested_sizeof(%[[VALUE_callback:[0-9]+]] callback: ptr<fn(i32, ptr<i32>) -> i32> [c="int (*)(int, int[4])"], %[[VALUE_b:[0-9]+]] b: ptr<i32> [array=4]) -> i32 [linkage=external] [c="int(int (*)(int, int[4]), int[4])"];
// DEFAULT-NEXT:     fn %[[VALUE_loop_cast:[0-9]+]] @loop_cast() -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         for %[[VALUE5:[0-9]+]]
// DEFAULT-NEXT:             init:
// DEFAULT-NEXT:                 let %[[VALUE_T_11:[0-9]+]] T: i32 [storage=automatic] = const<i32>(2);
// DEFAULT-NEXT:                 let %[[VALUE_value_2:[0-9]+]] value: i32 [storage=automatic] = add<i32, overflow=ub>(read<i32>(%[[VALUE_T_11]]), const<i32>(1));
// DEFAULT-NEXT:             condition: ne<i32>(add<i32, overflow=ub>(read<i32>(%[[VALUE_T_11]]), const<i32>(1)), const<i32>(0))
// DEFAULT-NEXT:             increment: {
// DEFAULT-NEXT:                 update<i32, result=new>(%[[VALUE_T_11]], add<i32, overflow=ub>(old<i32>, add<i32, overflow=ub>(read<i32>(%[[VALUE_T_11]]), const<i32>(1))));
// DEFAULT-NEXT:                 yield void;
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:             body:
// DEFAULT-NEXT:                 update<i32, result=new>(%[[VALUE_value_2]], add<i32, overflow=ub>(old<i32>, add<i32, overflow=ub>(read<i32>(%[[VALUE_T_11]]), const<i32>(1))));
// DEFAULT-NEXT:         return reinterpret<i32, reason=return>(reinterpret<i32, reason=explicit>(const<i32>(1)) [c="T"]);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_parameter_cast:[0-9]+]] @parameter_cast(%[[VALUE_T_12:[0-9]+]] T: i32, %[[VALUE_a_2:[0-9]+]] a: ptr<i32> [array=*]) -> i32 [linkage=external] [c="int(int, int[*])"];
// DEFAULT-NEXT:     fn %[[VALUE_nested_cast:[0-9]+]] @nested_cast(%[[VALUE_callback_2:[0-9]+]] callback: ptr<fn(i32, ptr<i32>) -> i32> [c="int (*)(int, int[*])"], %[[VALUE_b_2:[0-9]+]] b: ptr<i32> [array=1]) -> i32 [linkage=external] [c="int(int (*)(int, int[*]), int[1])"];
// DEFAULT-NEXT:     fn %[[VALUE_loop_generic:[0-9]+]] @loop_generic() -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         for %[[VALUE6:[0-9]+]]
// DEFAULT-NEXT:             init:
// DEFAULT-NEXT:                 let %[[VALUE_T_13:[0-9]+]] T: i32 [storage=automatic] = const<i32>(2);
// DEFAULT-NEXT:                 let %[[VALUE_value_3:[0-9]+]] value: i32 [storage=automatic] = const<i32>(1);
// DEFAULT-NEXT:             condition: ne<i32>(const<i32>(1), const<i32>(0))
// DEFAULT-NEXT:             increment: {
// DEFAULT-NEXT:                 update<i32, result=new>(%[[VALUE_T_13]], add<i32, overflow=ub>(old<i32>, const<i32>(1)));
// DEFAULT-NEXT:                 yield void;
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:             body:
// DEFAULT-NEXT:                 update<i32, result=new>(%[[VALUE_value_3]], add<i32, overflow=ub>(old<i32>, const<i32>(1)));
// DEFAULT-NEXT:         return const<i32>(1);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_parameter_generic:[0-9]+]] @parameter_generic(%[[VALUE_T_14:[0-9]+]] T: i32, %[[VALUE_a_3:[0-9]+]] a: ptr<i32> [array=1]) -> i32 [linkage=external] [c="int(int, int[1])"];
// DEFAULT-NEXT:     fn %[[VALUE_nested_generic:[0-9]+]] @nested_generic(%[[VALUE_callback_3:[0-9]+]] callback: ptr<fn(i32, ptr<i32>) -> i32> [c="int (*)(int, int[1])"], %[[VALUE_b_3:[0-9]+]] b: ptr<i32> [array=1]) -> i32 [linkage=external] [c="int(int (*)(int, int[1]), int[1])"];
// DEFAULT-NEXT:     fn %[[VALUE_loop_bound:[0-9]+]] @loop_bound() -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         for %[[VALUE7:[0-9]+]]
// DEFAULT-NEXT:             init:
// DEFAULT-NEXT:                 let %[[VALUE_T_15:[0-9]+]] T: i32 [storage=automatic] = const<i32>(2);
// DEFAULT-NEXT:                 let %[[VALUE_value_4:[0-9]+]] value: i32 [storage=automatic];
// DEFAULT-NEXT:                 let %[[VALUE8:[0-9]+]]: u64 [synthetic] = reinterpret<u64, reason=assign, fits=unknown>(widen<i64, reason=assign>(add<i32, overflow=ub>(read<i32>(%[[VALUE_T_15]]), const<i32>(1)))) [c="__size_t"];
// DEFAULT-NEXT:                 write<i32>(%[[VALUE_value_4]], reinterpret<i32, reason=assign, fits=unknown>(truncate<u32, reason=assign, fits=unknown>(mul<u64, overflow=wrap>(read<u64>(%[[VALUE8]]) [c="__size_t"], const<u64>(4) [c="__size_t"]))));
// DEFAULT-NEXT:             condition: {
// DEFAULT-NEXT:                 let %[[VALUE9:[0-9]+]]: u64 [synthetic] = reinterpret<u64, reason=assign, fits=unknown>(widen<i64, reason=assign>(add<i32, overflow=ub>(read<i32>(%[[VALUE_T_15]]), const<i32>(1)))) [c="__size_t"];
// DEFAULT-NEXT:                 yield ne<u64>(mul<u64, overflow=wrap>(read<u64>(%[[VALUE9]]) [c="__size_t"], const<u64>(4) [c="__size_t"]), const<u64>(0));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:             increment: {
// DEFAULT-NEXT:                 let %[[VALUE10:[0-9]+]]: u64 [synthetic] = reinterpret<u64, reason=assign, fits=unknown>(widen<i64, reason=assign>(add<i32, overflow=ub>(read<i32>(%[[VALUE_T_15]]), const<i32>(1)))) [c="__size_t"];
// DEFAULT-NEXT:                 let %[[VALUE11:[0-9]+]]: u64 [synthetic] = mul<u64, overflow=wrap>(read<u64>(%[[VALUE10]]) [c="__size_t"], const<u64>(4) [c="__size_t"]);
// DEFAULT-NEXT:                 update<i32, result=new>(%[[VALUE_T_15]], reinterpret<i32, reason=assign, fits=unknown>(truncate<u32, reason=assign, fits=unknown>(add<u64, overflow=wrap>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(old<i32>)) [c="__size_t"], read<u64>(%[[VALUE11]]) [c="__size_t"]))));
// DEFAULT-NEXT:                 yield void;
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:             body:
// DEFAULT-NEXT:                 let %[[VALUE12:[0-9]+]]: u64 [synthetic] = reinterpret<u64, reason=assign, fits=unknown>(widen<i64, reason=assign>(add<i32, overflow=ub>(read<i32>(%[[VALUE_T_15]]), const<i32>(1)))) [c="__size_t"];
// DEFAULT-NEXT:                 let %[[VALUE13:[0-9]+]]: u64 [synthetic] = mul<u64, overflow=wrap>(read<u64>(%[[VALUE12]]) [c="__size_t"], const<u64>(4) [c="__size_t"]);
// DEFAULT-NEXT:                 update<i32, result=new>(%[[VALUE_value_4]], reinterpret<i32, reason=assign, fits=unknown>(truncate<u32, reason=assign, fits=unknown>(add<u64, overflow=wrap>(reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(old<i32>)) [c="__size_t"], read<u64>(%[[VALUE13]]) [c="__size_t"]))));
// DEFAULT-NEXT:         return reinterpret<i32, reason=return, fits=unknown>(truncate<u32, reason=return, fits=always>(size_of<u64, array<i32, 1>>(4) [c="__size_t"]));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_parameter_bound:[0-9]+]] @parameter_bound(%[[VALUE_T_16:[0-9]+]] T: i32, %[[VALUE_a_4:[0-9]+]] a: ptr<i32> [array=*]) -> i32 [linkage=external] [c="int(int, int[*])"];
// DEFAULT-NEXT:     fn %[[VALUE_nested_bound:[0-9]+]] @nested_bound(%[[VALUE_callback_4:[0-9]+]] callback: ptr<fn(i32, ptr<i32>) -> i32> [c="int (*)(int, int[*])"], %[[VALUE_b_4:[0-9]+]] b: ptr<i32> [array=4]) -> i32 [linkage=external] [c="int(int (*)(int, int[*]), int[4])"];
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
