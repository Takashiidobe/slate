// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-ARGS --dump-ir --compact-ir

int change(void);
int *where(void);
int pair(int, int);
int g, kept;

int load_first(void) { return g + change(); }
int subtract(void) { return g - change(); }
int less(void) { return g < change(); }
int negated(void) { return -g + change(); }
int scaled(void) { return 2 * g + 1 + change(); }
int through(int *p) { return *p + change(); }
int private(int a) { return a + change(); }
int saved(void) { return g + (kept = change()); }
int arguments(void) { return pair(change(), g); }
void assign_load(void) { *where() = g; }
void assign_call(void) { *where() = change(); }
void assign_sum(void) { *where() = g + 1; }
void compound_load(void) { *where() += g; }
void compound_call(void) { *where() += change(); }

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
// IR-NEXT:     atomic_layout = unchanged;
// IR-NEXT:     alloca [padding=8, align=16];
// IR-NEXT:     global %[[VALUE_g:[0-9]+]] g: i32 [storage=static] [linkage=external];
// IR-NEXT:     global %[[VALUE_kept:[0-9]+]] kept: i32 [storage=static] [linkage=external];
// IR-NEXT:     fn %[[VALUE_change:[0-9]+]] @change() -> i32 [linkage=external];
// IR-NEXT:     fn %[[VALUE_where:[0-9]+]] @where() -> ptr<i32> [linkage=external];
// IR-NEXT:     fn %[[VALUE_pair:[0-9]+]] @pair(%[[VALUE0:[0-9]+]] <unnamed>: i32, %[[VALUE1:[0-9]+]] <unnamed>: i32) -> i32 [linkage=external];
// IR-NEXT:     fn %[[VALUE_load_first:[0-9]+]] @load_first() -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         let %[[VALUE2:[0-9]+]]: i32 [synthetic] = call<i32>(%[[VALUE_change]]);
// IR-NEXT:         return add<i32>(read<i32>(%[[VALUE_g]]), read<i32>(%[[VALUE2]]));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_subtract:[0-9]+]] @subtract() -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         return sub<i32>(read<i32>(%[[VALUE_g]]), call<i32>(%[[VALUE_change]]));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_less:[0-9]+]] @less() -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         let %[[VALUE3:[0-9]+]]: i32 [synthetic] = call<i32>(%[[VALUE_change]]);
// IR-NEXT:         return from_bool<i32>(lt<i32>(read<i32>(%[[VALUE_g]]), read<i32>(%[[VALUE3]])));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_negated:[0-9]+]] @negated() -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         let %[[VALUE4:[0-9]+]]: i32 [synthetic] = call<i32>(%[[VALUE_change]]);
// IR-NEXT:         return add<i32>(neg<i32>(read<i32>(%[[VALUE_g]])), read<i32>(%[[VALUE4]]));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_scaled:[0-9]+]] @scaled() -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         return add<i32>(add<i32>(mul<i32>(const<i32>(2), read<i32>(%[[VALUE_g]])), const<i32>(1)), call<i32>(%[[VALUE_change]]));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_through:[0-9]+]] @through(%[[VALUE_p:[0-9]+]] p: ptr<i32>) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         return add<i32>(read<i32>(deref(read<ptr<i32>>(%[[VALUE_p]]))), call<i32>(%[[VALUE_change]]));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_private:[0-9]+]] @private(%[[VALUE_a:[0-9]+]] a: i32) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         return add<i32>(read<i32>(%[[VALUE_a]]), call<i32>(%[[VALUE_change]]));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_saved:[0-9]+]] @saved() -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         let %[[VALUE5:[0-9]+]]: i32 [synthetic] = call<i32>(%[[VALUE_change]]);
// IR-NEXT:         write<i32>(%[[VALUE_kept]], read<i32>(%[[VALUE5]]));
// IR-NEXT:         return add<i32>(read<i32>(%[[VALUE_g]]), read<i32>(%[[VALUE5]]));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_arguments:[0-9]+]] @arguments() -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         let %[[VALUE6:[0-9]+]]: i32 [synthetic] = read<i32>(%[[VALUE_g]]);
// IR-NEXT:         return call<i32>(%[[VALUE_pair]], call<i32>(%[[VALUE_change]]), read<i32>(%[[VALUE6]]));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_assign_load:[0-9]+]] @assign_load() -> void [linkage=external] [fallthrough=ret_void] {
// IR-NEXT:         let %[[VALUE7:[0-9]+]]: ptr<i32> [synthetic] = call<ptr<i32>>(%[[VALUE_where]]);
// IR-NEXT:         write<i32>(deref(read<ptr<i32>>(%[[VALUE7]])), read<i32>(%[[VALUE_g]]));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_assign_call:[0-9]+]] @assign_call() -> void [linkage=external] [fallthrough=ret_void] {
// IR-NEXT:         let %[[VALUE8:[0-9]+]]: ptr<i32> [synthetic] = call<ptr<i32>>(%[[VALUE_where]]);
// IR-NEXT:         write<i32>(deref(read<ptr<i32>>(%[[VALUE8]])), call<i32>(%[[VALUE_change]]));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_assign_sum:[0-9]+]] @assign_sum() -> void [linkage=external] [fallthrough=ret_void] {
// IR-NEXT:         write<i32>(deref(call<ptr<i32>>(%[[VALUE_where]])), add<i32>(read<i32>(%[[VALUE_g]]), const<i32>(1)));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_compound_load:[0-9]+]] @compound_load() -> void [linkage=external] [fallthrough=ret_void] {
// IR-NEXT:         let %[[VALUE9:[0-9]+]]: ptr<i32> [synthetic] = call<ptr<i32>>(%[[VALUE_where]]);
// IR-NEXT:         update<i32, result=new>(deref(read<ptr<i32>>(%[[VALUE9]])), add<i32>(old<i32>, read<i32>(%[[VALUE_g]])));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_compound_call:[0-9]+]] @compound_call() -> void [linkage=external] [fallthrough=ret_void] {
// IR-NEXT:         let %[[VALUE10:[0-9]+]]: i32 [synthetic] = call<i32>(%[[VALUE_change]]);
// IR-NEXT:         let %[[VALUE11:[0-9]+]]: ptr<i32> [synthetic] = call<ptr<i32>>(%[[VALUE_where]]);
// IR-NEXT:         update<i32, result=new>(deref(read<ptr<i32>>(%[[VALUE11]])), add<i32>(old<i32>, read<i32>(%[[VALUE10]])));
// IR-NEXT:     }
// IR-NEXT: }
// SLATE-FILECHECK-END IR
