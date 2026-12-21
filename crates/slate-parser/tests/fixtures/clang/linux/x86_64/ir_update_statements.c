// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-ARGS --dump-ir
struct node { int val; struct node *prev; unsigned bits : 3; };
int next(void);
int *where(void);
int global;

void address(struct node *cur) { cur->prev->val += 10; }
void promoted(char *c) { *c += 1; }
void pointer(int **p) { (*p)++; }
void bit_field(struct node *n) { n->bits += 1; }
void floating(float *f) { *f *= 2.0; }
void volatile_place(volatile int *p) { *p += 2; }
void volatile_address(int *volatile *p) { **p += 2; }
void captured(int *p) { *p += next(); }
void effectful_place(void) { *where() += global; }
void index_effect(int *a, int i) { a[i++] += 10; }
void written_out(int *p) { *p = *p + 2; }
void atomic(_Atomic int *p) { *p += 2; }
void comma(int a, int b) { a++, b--; }
void loop(int n) { for (int i = 0; i < n; i++) next(); }
int used(int *p) { return *p += 2; }
int postfix(int *p) { return (*p)++; }
void pre_increment(int x) { ++x; }
void pre_decrement(int *p) { --*p; }
void pre_pointer(char **p) { ++*p; }
void pre_bit_field(struct node *n) { ++n->bits; }
void pre_volatile(volatile int *p) { ++*p; }
void pre_comma(int a, int b) { ++a, --b; }
void pre_loop(int n) { for (int i = 0; i < n; ++i) next(); }
void pre_conditional(int c, int a, int b) { c ? ++a : --b; }
void pre_void_cast(int x) { (void)++x; }
void pre_logical(int c, int x) { c && ++x; }
void pre_nested(int c, int a, int b) { c ? (++a, --b) : (void)next(); }
void comma_volatile(int a, volatile int *p) { a++, *p; }
int pre_used(int *p) { return ++*p; }
int pre_used_decrement(int x) { return --x; }
int pre_used_volatile(volatile int *p) { return ++*p; }
int pre_used_bit_field(struct node *n) { return ++n->bits; }
void unsequenced(int i) { i += i++; }

// SLATE-FILECHECK-BEGIN IR
// IR: module {
// IR-NEXT:     target "x86_64-unknown-linux-gnu" {
// IR-NEXT:         endian = little;
// IR-NEXT:         pointer [size=8, align=8];
// IR-NEXT:         stack_alignment = 16;
// IR-NEXT:         long_double = f80;
// IR-NEXT:         storage bool [size=1, align=1];
// IR-NEXT:         storage i8, u8 [size=1, align=1];
// IR-NEXT:         storage i16, u16 [size=2, align=2];
// IR-NEXT:         storage i32, u32 [size=4, align=4];
// IR-NEXT:         storage i64, u64 [size=8, align=8];
// IR-NEXT:         storage i128, u128 [size=16, align=16];
// IR-NEXT:         storage bf16 [size=2, align=2];
// IR-NEXT:         storage f16 [size=2, align=2];
// IR-NEXT:         storage f32 [size=4, align=4];
// IR-NEXT:         storage f64 [size=8, align=8];
// IR-NEXT:         storage f80 [size=16, align=16];
// IR-NEXT:         storage f128 [size=16, align=16];
// IR-NEXT:         storage d32 [size=4, align=4];
// IR-NEXT:         storage d64 [size=8, align=8];
// IR-NEXT:         storage d128 [size=16, align=16];
// IR-NEXT:     }
// IR-NEXT:     atomic_layout = promote;
// IR-NEXT:     type @type[[TYPE_node:[0-9]+]] node = struct {
// IR-NEXT:         field0 val: i32;
// IR-NEXT:         field1 prev: ptr<@type[[TYPE_node]]>;
// IR-NEXT:         field2 bits: u32 : 3;
// IR-NEXT:     } [size=24, align=8, offsets=[0, 8, 16], bit_offsets=[None, None, Some(128)], bit_units=[(16, 1)], field_units=[None, None, Some(0)]];
// IR-NEXT:     global %[[VALUE_global:[0-9]+]] global: i32 [storage=static] [linkage=external];
// IR-NEXT:     fn %[[VALUE_next:[0-9]+]] @next() -> i32 [linkage=external];
// IR-NEXT:     fn %[[VALUE_where:[0-9]+]] @where() -> ptr<i32> [linkage=external];
// IR-NEXT:     fn %[[VALUE_address:[0-9]+]] @address(%[[VALUE_cur:[0-9]+]] cur: ptr<@type[[TYPE_node]]>) -> void [linkage=external] [fallthrough=ret_void] {
// IR-NEXT:         update<i32, result=new>(field0(deref(read<ptr<@type[[TYPE_node]]>>(field1(deref(read<ptr<@type[[TYPE_node]]>>(%[[VALUE_cur]])))))), add<i32, overflow=ub>(old<i32>, const<i32>(10)));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_promoted:[0-9]+]] @promoted(%[[VALUE_c:[0-9]+]] c: ptr<i8>) -> void [linkage=external] [fallthrough=ret_void] {
// IR-NEXT:         update<i8, result=new>(deref(read<ptr<i8>>(%[[VALUE_c]])), truncate<i8, reason=assign, fits=unknown>(add<i32, overflow=ub>(widen<i32, reason=promotion>(old<i8>), const<i32>(1))));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_pointer:[0-9]+]] @pointer(%[[VALUE_p:[0-9]+]] p: ptr<ptr<i32>>) -> void [linkage=external] [fallthrough=ret_void] {
// IR-NEXT:         update<ptr<i32>, result=new>(deref(read<ptr<ptr<i32>>>(%[[VALUE_p]])), ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(old<ptr<i32>>, const<i32>(1)));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_bit_field:[0-9]+]] @bit_field(%[[VALUE_n:[0-9]+]] n: ptr<@type[[TYPE_node]]>) -> void [linkage=external] [fallthrough=ret_void] {
// IR-NEXT:         update<u32, result=new>(bitfield2<unit=0, bytes=16..17, bits=0..3>(deref(read<ptr<@type[[TYPE_node]]>>(%[[VALUE_n]]))), reinterpret<u32, reason=assign, fits=unknown>(add<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(1))));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_floating:[0-9]+]] @floating(%[[VALUE_f:[0-9]+]] f: ptr<f32>) -> void [linkage=external] [fallthrough=ret_void] {
// IR-NEXT:         update<f32, result=new>(deref(read<ptr<f32>>(%[[VALUE_f]])), float_narrow<f32, reason=assign, rounding=nearest_even, exceptions=ignore>(mul<f64, rounding=nearest_even, exceptions=ignore, contract=on>(float_widen<f64, reason=usual_arith>(old<f32>), const<f64>(2.0))));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_volatile_place:[0-9]+]] @volatile_place(%[[VALUE_p_2:[0-9]+]] p: ptr<volatile i32>) -> void [linkage=external] [fallthrough=ret_void] {
// IR-NEXT:         update<i32, result=new, volatile>(deref(read<ptr<volatile i32>>(%[[VALUE_p_2]])), add<i32, overflow=ub>(old<i32>, const<i32>(2)));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_volatile_address:[0-9]+]] @volatile_address(%[[VALUE_p_3:[0-9]+]] p: ptr<volatile ptr<i32>>) -> void [linkage=external] [fallthrough=ret_void] {
// IR-NEXT:         let %[[VALUE0:[0-9]+]]: ptr<i32> [synthetic] = read<ptr<i32>, volatile>(deref(read<ptr<volatile ptr<i32>>>(%[[VALUE_p_3]])));
// IR-NEXT:         update<i32, result=new>(deref(read<ptr<i32>>(%[[VALUE0]])), add<i32, overflow=ub>(old<i32>, const<i32>(2)));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_captured:[0-9]+]] @captured(%[[VALUE_p_4:[0-9]+]] p: ptr<i32>) -> void [linkage=external] [fallthrough=ret_void] {
// IR-NEXT:         let %[[VALUE1:[0-9]+]]: i32 [synthetic] = call<i32, signature=fn() -> i32>(%[[VALUE_next]]);
// IR-NEXT:         update<i32, result=new>(deref(read<ptr<i32>>(%[[VALUE_p_4]])), add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE1]])));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_effectful_place:[0-9]+]] @effectful_place() -> void [linkage=external] [fallthrough=ret_void] {
// IR-NEXT:         let %[[VALUE2:[0-9]+]]: i32 [synthetic] = read<i32>(%[[VALUE_global]]);
// IR-NEXT:         let %[[VALUE3:[0-9]+]]: ptr<i32> [synthetic] = call<ptr<i32>, signature=fn() -> ptr<i32>>(%[[VALUE_where]]);
// IR-NEXT:         update<i32, result=new>(deref(read<ptr<i32>>(%[[VALUE3]])), add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE2]])));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_index_effect:[0-9]+]] @index_effect(%[[VALUE_a:[0-9]+]] a: ptr<i32>, %[[VALUE_i:[0-9]+]] i: i32) -> void [linkage=external] [fallthrough=ret_void] {
// IR-NEXT:         let %[[VALUE4:[0-9]+]]: i32 [synthetic] = read<i32>(%[[VALUE_i]]);
// IR-NEXT:         let %[[VALUE5:[0-9]+]]: i32 [synthetic] = add<i32, overflow=ub>(read<i32>(%[[VALUE4]]), const<i32>(1));
// IR-NEXT:         write<i32>(%[[VALUE_i]], read<i32>(%[[VALUE5]]));
// IR-NEXT:         let %[[VALUE6:[0-9]+]]: ptr<i32> [synthetic] = ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(read<ptr<i32>>(%[[VALUE_a]]), read<i32>(%[[VALUE4]]));
// IR-NEXT:         update<i32, result=new>(deref(read<ptr<i32>>(%[[VALUE6]])), add<i32, overflow=ub>(old<i32>, const<i32>(10)));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_written_out:[0-9]+]] @written_out(%[[VALUE_p_5:[0-9]+]] p: ptr<i32>) -> void [linkage=external] [fallthrough=ret_void] {
// IR-NEXT:         write<i32>(deref(read<ptr<i32>>(%[[VALUE_p_5]])), add<i32, overflow=ub>(read<i32>(deref(read<ptr<i32>>(%[[VALUE_p_5]]))), const<i32>(2)));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_atomic:[0-9]+]] @atomic(%[[VALUE_p_6:[0-9]+]] p: ptr<atomic i32>) -> void [linkage=external] [fallthrough=ret_void] {
// IR-NEXT:         let %[[VALUE7:[0-9]+]]: i32 [synthetic] = update<i32, result=new, atomic=seq_cst>(deref(read<ptr<atomic i32>>(%[[VALUE_p_6]])), add<i32, overflow=ub>(old<i32>, const<i32>(2)));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_comma:[0-9]+]] @comma(%[[VALUE_a_2:[0-9]+]] a: i32, %[[VALUE_b:[0-9]+]] b: i32) -> void [linkage=external] [fallthrough=ret_void] {
// IR-NEXT:         update<i32, result=new>(%[[VALUE_a_2]], add<i32, overflow=ub>(old<i32>, const<i32>(1)));
// IR-NEXT:         update<i32, result=new>(%[[VALUE_b]], sub<i32, overflow=ub>(old<i32>, const<i32>(1)));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_loop:[0-9]+]] @loop(%[[VALUE_n_2:[0-9]+]] n: i32) -> void [linkage=external] [fallthrough=ret_void] {
// IR-NEXT:         for %[[VALUE8:[0-9]+]]
// IR-NEXT:             init:
// IR-NEXT:                 let %[[VALUE_i_2:[0-9]+]] i: i32 [storage=automatic] = const<i32>(0);
// IR-NEXT:             condition: lt<i32>(read<i32>(%[[VALUE_i_2]]), read<i32>(%[[VALUE_n_2]]))
// IR-NEXT:             increment: {
// IR-NEXT:                 update<i32, result=new>(%[[VALUE_i_2]], add<i32, overflow=ub>(old<i32>, const<i32>(1)));
// IR-NEXT:                 yield void;
// IR-NEXT:             }
// IR-NEXT:             body:
// IR-NEXT:                 call<i32, signature=fn() -> i32>(%[[VALUE_next]]);
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_used:[0-9]+]] @used(%[[VALUE_p_7:[0-9]+]] p: ptr<i32>) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         let %[[VALUE9:[0-9]+]]: ptr<i32> [synthetic] = read<ptr<i32>>(%[[VALUE_p_7]]);
// IR-NEXT:         let %[[VALUE10:[0-9]+]]: i32 [synthetic] = read<i32>(deref(read<ptr<i32>>(%[[VALUE9]])));
// IR-NEXT:         let %[[VALUE11:[0-9]+]]: i32 [synthetic] = add<i32, overflow=ub>(read<i32>(%[[VALUE10]]), const<i32>(2));
// IR-NEXT:         write<i32>(deref(read<ptr<i32>>(%[[VALUE9]])), read<i32>(%[[VALUE11]]));
// IR-NEXT:         return read<i32>(%[[VALUE11]]);
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_postfix:[0-9]+]] @postfix(%[[VALUE_p_8:[0-9]+]] p: ptr<i32>) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         let %[[VALUE12:[0-9]+]]: ptr<i32> [synthetic] = read<ptr<i32>>(%[[VALUE_p_8]]);
// IR-NEXT:         let %[[VALUE13:[0-9]+]]: i32 [synthetic] = read<i32>(deref(read<ptr<i32>>(%[[VALUE12]])));
// IR-NEXT:         let %[[VALUE14:[0-9]+]]: i32 [synthetic] = add<i32, overflow=ub>(read<i32>(%[[VALUE13]]), const<i32>(1));
// IR-NEXT:         write<i32>(deref(read<ptr<i32>>(%[[VALUE12]])), read<i32>(%[[VALUE14]]));
// IR-NEXT:         return read<i32>(%[[VALUE13]]);
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_pre_increment:[0-9]+]] @pre_increment(%[[VALUE_x:[0-9]+]] x: i32) -> void [linkage=external] [fallthrough=ret_void] {
// IR-NEXT:         update<i32, result=new>(%[[VALUE_x]], add<i32, overflow=ub>(old<i32>, const<i32>(1)));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_pre_decrement:[0-9]+]] @pre_decrement(%[[VALUE_p_9:[0-9]+]] p: ptr<i32>) -> void [linkage=external] [fallthrough=ret_void] {
// IR-NEXT:         update<i32, result=new>(deref(read<ptr<i32>>(%[[VALUE_p_9]])), sub<i32, overflow=ub>(old<i32>, const<i32>(1)));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_pre_pointer:[0-9]+]] @pre_pointer(%[[VALUE_p_10:[0-9]+]] p: ptr<ptr<i8>>) -> void [linkage=external] [fallthrough=ret_void] {
// IR-NEXT:         update<ptr<i8>, result=new>(deref(read<ptr<ptr<i8>>>(%[[VALUE_p_10]])), ptr_offset<ptr<i8>, subtract=false, element=i8, overflow=ub>(old<ptr<i8>>, const<i32>(1)));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_pre_bit_field:[0-9]+]] @pre_bit_field(%[[VALUE_n_3:[0-9]+]] n: ptr<@type[[TYPE_node]]>) -> void [linkage=external] [fallthrough=ret_void] {
// IR-NEXT:         update<u32, result=new>(bitfield2<unit=0, bytes=16..17, bits=0..3>(deref(read<ptr<@type[[TYPE_node]]>>(%[[VALUE_n_3]]))), reinterpret<u32, reason=assign, fits=unknown>(add<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(old<u32>), const<i32>(1))));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_pre_volatile:[0-9]+]] @pre_volatile(%[[VALUE_p_11:[0-9]+]] p: ptr<volatile i32>) -> void [linkage=external] [fallthrough=ret_void] {
// IR-NEXT:         update<i32, result=new, volatile>(deref(read<ptr<volatile i32>>(%[[VALUE_p_11]])), add<i32, overflow=ub>(old<i32>, const<i32>(1)));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_pre_comma:[0-9]+]] @pre_comma(%[[VALUE_a_3:[0-9]+]] a: i32, %[[VALUE_b_2:[0-9]+]] b: i32) -> void [linkage=external] [fallthrough=ret_void] {
// IR-NEXT:         update<i32, result=new>(%[[VALUE_a_3]], add<i32, overflow=ub>(old<i32>, const<i32>(1)));
// IR-NEXT:         update<i32, result=new>(%[[VALUE_b_2]], sub<i32, overflow=ub>(old<i32>, const<i32>(1)));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_pre_loop:[0-9]+]] @pre_loop(%[[VALUE_n_4:[0-9]+]] n: i32) -> void [linkage=external] [fallthrough=ret_void] {
// IR-NEXT:         for %[[VALUE15:[0-9]+]]
// IR-NEXT:             init:
// IR-NEXT:                 let %[[VALUE_i_3:[0-9]+]] i: i32 [storage=automatic] = const<i32>(0);
// IR-NEXT:             condition: lt<i32>(read<i32>(%[[VALUE_i_3]]), read<i32>(%[[VALUE_n_4]]))
// IR-NEXT:             increment: {
// IR-NEXT:                 update<i32, result=new>(%[[VALUE_i_3]], add<i32, overflow=ub>(old<i32>, const<i32>(1)));
// IR-NEXT:                 yield void;
// IR-NEXT:             }
// IR-NEXT:             body:
// IR-NEXT:                 call<i32, signature=fn() -> i32>(%[[VALUE_next]]);
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_pre_conditional:[0-9]+]] @pre_conditional(%[[VALUE_c_2:[0-9]+]] c: i32, %[[VALUE_a_4:[0-9]+]] a: i32, %[[VALUE_b_3:[0-9]+]] b: i32) -> void [linkage=external] [fallthrough=ret_void] {
// IR-NEXT:         if ne<i32>(read<i32>(%[[VALUE_c_2]]), const<i32>(0))
// IR-NEXT:             update<i32, result=new>(%[[VALUE_a_4]], add<i32, overflow=ub>(old<i32>, const<i32>(1)));
// IR-NEXT:         else
// IR-NEXT:             update<i32, result=new>(%[[VALUE_b_3]], sub<i32, overflow=ub>(old<i32>, const<i32>(1)));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_pre_void_cast:[0-9]+]] @pre_void_cast(%[[VALUE_x_2:[0-9]+]] x: i32) -> void [linkage=external] [fallthrough=ret_void] {
// IR-NEXT:         update<i32, result=new>(%[[VALUE_x_2]], add<i32, overflow=ub>(old<i32>, const<i32>(1)));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_pre_logical:[0-9]+]] @pre_logical(%[[VALUE_c_3:[0-9]+]] c: i32, %[[VALUE_x_3:[0-9]+]] x: i32) -> void [linkage=external] [fallthrough=ret_void] {
// IR-NEXT:         let %[[VALUE16:[0-9]+]]: bool [synthetic];
// IR-NEXT:         if ne<i32>(read<i32>(%[[VALUE_c_3]]), const<i32>(0))
// IR-NEXT:             let %[[VALUE17:[0-9]+]]: i32 [synthetic] = read<i32>(%[[VALUE_x_3]]);
// IR-NEXT:             let %[[VALUE18:[0-9]+]]: i32 [synthetic] = add<i32, overflow=ub>(read<i32>(%[[VALUE17]]), const<i32>(1));
// IR-NEXT:             write<i32>(%[[VALUE_x_3]], read<i32>(%[[VALUE18]]));
// IR-NEXT:             write<bool>(%[[VALUE16]], ne<i32>(read<i32>(%[[VALUE18]]), const<i32>(0)));
// IR-NEXT:         else
// IR-NEXT:             write<bool>(%[[VALUE16]], const<bool>(false));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_pre_nested:[0-9]+]] @pre_nested(%[[VALUE_c_4:[0-9]+]] c: i32, %[[VALUE_a_5:[0-9]+]] a: i32, %[[VALUE_b_4:[0-9]+]] b: i32) -> void [linkage=external] [fallthrough=ret_void] {
// IR-NEXT:         if ne<i32>(read<i32>(%[[VALUE_c_4]]), const<i32>(0))
// IR-NEXT:             update<i32, result=new>(%[[VALUE_a_5]], add<i32, overflow=ub>(old<i32>, const<i32>(1)));
// IR-NEXT:             update<i32, result=new>(%[[VALUE_b_4]], sub<i32, overflow=ub>(old<i32>, const<i32>(1)));
// IR-NEXT:         else
// IR-NEXT:             call<i32, signature=fn() -> i32>(%[[VALUE_next]]);
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_comma_volatile:[0-9]+]] @comma_volatile(%[[VALUE_a_6:[0-9]+]] a: i32, %[[VALUE_p_12:[0-9]+]] p: ptr<volatile i32>) -> void [linkage=external] [fallthrough=ret_void] {
// IR-NEXT:         update<i32, result=new>(%[[VALUE_a_6]], add<i32, overflow=ub>(old<i32>, const<i32>(1)));
// IR-NEXT:         read<i32, volatile>(deref(read<ptr<volatile i32>>(%[[VALUE_p_12]])));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_pre_used:[0-9]+]] @pre_used(%[[VALUE_p_13:[0-9]+]] p: ptr<i32>) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         let %[[VALUE19:[0-9]+]]: ptr<i32> [synthetic] = read<ptr<i32>>(%[[VALUE_p_13]]);
// IR-NEXT:         let %[[VALUE20:[0-9]+]]: i32 [synthetic] = read<i32>(deref(read<ptr<i32>>(%[[VALUE19]])));
// IR-NEXT:         let %[[VALUE21:[0-9]+]]: i32 [synthetic] = add<i32, overflow=ub>(read<i32>(%[[VALUE20]]), const<i32>(1));
// IR-NEXT:         write<i32>(deref(read<ptr<i32>>(%[[VALUE19]])), read<i32>(%[[VALUE21]]));
// IR-NEXT:         return read<i32>(%[[VALUE21]]);
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_pre_used_decrement:[0-9]+]] @pre_used_decrement(%[[VALUE_x_4:[0-9]+]] x: i32) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         let %[[VALUE22:[0-9]+]]: i32 [synthetic] = read<i32>(%[[VALUE_x_4]]);
// IR-NEXT:         let %[[VALUE23:[0-9]+]]: i32 [synthetic] = sub<i32, overflow=ub>(read<i32>(%[[VALUE22]]), const<i32>(1));
// IR-NEXT:         write<i32>(%[[VALUE_x_4]], read<i32>(%[[VALUE23]]));
// IR-NEXT:         return read<i32>(%[[VALUE23]]);
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_pre_used_volatile:[0-9]+]] @pre_used_volatile(%[[VALUE_p_14:[0-9]+]] p: ptr<volatile i32>) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         let %[[VALUE24:[0-9]+]]: ptr<volatile i32> [synthetic] = read<ptr<volatile i32>>(%[[VALUE_p_14]]);
// IR-NEXT:         let %[[VALUE25:[0-9]+]]: i32 [synthetic] = read<i32, volatile>(deref(read<ptr<volatile i32>>(%[[VALUE24]])));
// IR-NEXT:         let %[[VALUE26:[0-9]+]]: i32 [synthetic] = add<i32, overflow=ub>(read<i32>(%[[VALUE25]]), const<i32>(1));
// IR-NEXT:         write<i32, volatile>(deref(read<ptr<volatile i32>>(%[[VALUE24]])), read<i32>(%[[VALUE26]]));
// IR-NEXT:         return read<i32>(%[[VALUE26]]);
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_pre_used_bit_field:[0-9]+]] @pre_used_bit_field(%[[VALUE_n_5:[0-9]+]] n: ptr<@type[[TYPE_node]]>) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         let %[[VALUE27:[0-9]+]]: ptr<@type[[TYPE_node]]> [synthetic] = read<ptr<@type[[TYPE_node]]>>(%[[VALUE_n_5]]);
// IR-NEXT:         let %[[VALUE28:[0-9]+]]: u32 [synthetic] = read<u32>(bitfield2<unit=0, bytes=16..17, bits=0..3>(deref(read<ptr<@type[[TYPE_node]]>>(%[[VALUE27]]))));
// IR-NEXT:         let %[[VALUE29:[0-9]+]]: u32 [synthetic] = reinterpret<u32, reason=assign, fits=unknown>(add<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(read<u32>(%[[VALUE28]])), const<i32>(1)));
// IR-NEXT:         write<u32>(bitfield2<unit=0, bytes=16..17, bits=0..3>(deref(read<ptr<@type[[TYPE_node]]>>(%[[VALUE27]]))), read<u32>(%[[VALUE29]]));
// IR-NEXT:         return reinterpret<i32, reason=promotion, fits=unknown>(widen<u32, reason=assign>(truncate<u3b, reason=assign, fits=unknown>(read<u32>(%[[VALUE29]]))));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_unsequenced:[0-9]+]] @unsequenced(%[[VALUE_i_4:[0-9]+]] i: i32) -> void [linkage=external] [fallthrough=ret_void] {
// IR-NEXT:         let %[[VALUE30:[0-9]+]]: i32 [synthetic] = read<i32>(%[[VALUE_i_4]]);
// IR-NEXT:         let %[[VALUE31:[0-9]+]]: i32 [synthetic] = add<i32, overflow=ub>(read<i32>(%[[VALUE30]]), const<i32>(1));
// IR-NEXT:         write<i32>(%[[VALUE_i_4]], read<i32>(%[[VALUE31]]));
// IR-NEXT:         let %[[VALUE32:[0-9]+]]: i32 [synthetic] = read<i32>(%[[VALUE30]]);
// IR-NEXT:         update<i32, result=new>(%[[VALUE_i_4]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE32]])));
// IR-NEXT:     }
// IR-NEXT: }
// SLATE-FILECHECK-END IR
