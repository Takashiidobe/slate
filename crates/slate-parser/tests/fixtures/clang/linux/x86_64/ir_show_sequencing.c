// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-ARGS --dump-ir --show-sequencing

int f(int a, int b);

void assignment(int *p, int *q) { *p = (*q)++; }
void comma(int *p, int *q) { *p = ((*q)++, *q); }
void compound(int *a, int *p, int *q) { a[(*p)++] += *q; }
void branch(int take, int *p, int *q) { *p = take ? (*q)++ : 9; }
int arguments(int *p, int *q) { return f((*p)++, (*q)++); }
void builtin(int *p, int *q) { *p = __atomic_fetch_add(q, 1, 5); }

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
// IR-NEXT:     fn %[[VALUE_f:[0-9]+]] @f(%[[VALUE_a:[0-9]+]] a: i32, %[[VALUE_b:[0-9]+]] b: i32) -> i32 [linkage=external];
// IR-NEXT:     fn %[[VALUE_assignment:[0-9]+]] @assignment(%[[VALUE_p:[0-9]+]] p: ptr<i32>, %[[VALUE_q:[0-9]+]] q: ptr<i32>) -> void [linkage=external] [fallthrough=ret_void] {
// IR-NEXT:         let %[[VALUE0:[0-9]+]]: ptr<i32> [synthetic] = read<ptr<i32>>(%[[VALUE_q]]) [statement_sequencing="operand#0.1 begin#0"];
// IR-NEXT:         let %[[VALUE1:[0-9]+]]: i32 [synthetic] = read<i32>(deref(read<ptr<i32>>(%[[VALUE0]]))) [statement_sequencing="operand#0.1"];
// IR-NEXT:         let %[[VALUE2:[0-9]+]]: i32 [synthetic] = add<i32, overflow=ub>(read<i32>(%[[VALUE1]]), const<i32>(1)) [statement_sequencing="operand#0.1"];
// IR-NEXT:         write<i32>(deref(read<ptr<i32>>(%[[VALUE0]])), read<i32>(%[[VALUE2]])) [statement_sequencing="operand#0.1"];
// IR-NEXT:         write<i32>(deref(read<ptr<i32>>(%[[VALUE_p]]) [sequencing="operand#0.0"]), read<i32>(%[[VALUE1]]) [sequencing="operand#0.1"]) [statement_sequencing="store#0"];
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_comma:[0-9]+]] @comma(%[[VALUE_p_2:[0-9]+]] p: ptr<i32>, %[[VALUE_q_2:[0-9]+]] q: ptr<i32>) -> void [linkage=external] [fallthrough=ret_void] {
// IR-NEXT:         update<i32, result=new>(deref(read<ptr<i32>>(%[[VALUE_q_2]])), add<i32, overflow=ub>(old<i32>, const<i32>(1))) [statement_sequencing="completed#1 operand#1.1 begin#1"];
// IR-NEXT:         write<i32>(deref(read<ptr<i32>>(%[[VALUE_p_2]]) [sequencing="operand#1.0"]), read<i32>(deref(read<ptr<i32>>(%[[VALUE_q_2]]))) [sequencing="operand#1.1"]) [statement_sequencing="store#1"];
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_compound:[0-9]+]] @compound(%[[VALUE_a_2:[0-9]+]] a: ptr<i32>, %[[VALUE_p_3:[0-9]+]] p: ptr<i32>, %[[VALUE_q_3:[0-9]+]] q: ptr<i32>) -> void [linkage=external] [fallthrough=ret_void] {
// IR-NEXT:         let %[[VALUE3:[0-9]+]]: i32 [synthetic] = read<i32>(deref(read<ptr<i32>>(%[[VALUE_q_3]]))) [statement_sequencing="operand#2.1 begin#2"];
// IR-NEXT:         let %[[VALUE4:[0-9]+]]: ptr<i32> [synthetic] = read<ptr<i32>>(%[[VALUE_p_3]]) [statement_sequencing="operand#3.1 begin#3 operand#2.0"];
// IR-NEXT:         let %[[VALUE5:[0-9]+]]: i32 [synthetic] = read<i32>(deref(read<ptr<i32>>(%[[VALUE4]]))) [statement_sequencing="operand#3.1 operand#2.0"];
// IR-NEXT:         let %[[VALUE6:[0-9]+]]: i32 [synthetic] = add<i32, overflow=ub>(read<i32>(%[[VALUE5]]), const<i32>(1)) [statement_sequencing="operand#3.1 operand#2.0"];
// IR-NEXT:         write<i32>(deref(read<ptr<i32>>(%[[VALUE4]])), read<i32>(%[[VALUE6]])) [statement_sequencing="operand#3.1 operand#2.0"];
// IR-NEXT:         let %[[VALUE7:[0-9]+]]: ptr<i32> [synthetic] = ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(read<ptr<i32>>(%[[VALUE_a_2]]) [sequencing="operand#3.0"], read<i32>(%[[VALUE5]]) [sequencing="operand#3.1"]) [statement_sequencing="operand#2.0"];
// IR-NEXT:         update<i32, result=new>(deref(read<ptr<i32>>(%[[VALUE7]]) [sequencing="operand#2.0"]), add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE3]])) [sequencing="operand#2.1"]) [statement_sequencing="store#2"];
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_branch:[0-9]+]] @branch(%[[VALUE_take:[0-9]+]] take: i32, %[[VALUE_p_4:[0-9]+]] p: ptr<i32>, %[[VALUE_q_4:[0-9]+]] q: ptr<i32>) -> void [linkage=external] [fallthrough=ret_void] {
// IR-NEXT:         let %[[VALUE8:[0-9]+]]: i32 [synthetic] [statement_sequencing="operand#4.1 begin#4"];
// IR-NEXT:         if ne<i32>(read<i32>(%[[VALUE_take]]), const<i32>(0)) [statement_sequencing="operand#4.1"]
// IR-NEXT:             let %[[VALUE9:[0-9]+]]: ptr<i32> [synthetic] = read<ptr<i32>>(%[[VALUE_q_4]]);
// IR-NEXT:             let %[[VALUE10:[0-9]+]]: i32 [synthetic] = read<i32>(deref(read<ptr<i32>>(%[[VALUE9]])));
// IR-NEXT:             let %[[VALUE11:[0-9]+]]: i32 [synthetic] = add<i32, overflow=ub>(read<i32>(%[[VALUE10]]), const<i32>(1));
// IR-NEXT:             write<i32>(deref(read<ptr<i32>>(%[[VALUE9]])), read<i32>(%[[VALUE11]]));
// IR-NEXT:             write<i32>(%[[VALUE8]], read<i32>(%[[VALUE10]]));
// IR-NEXT:         else
// IR-NEXT:             write<i32>(%[[VALUE8]], const<i32>(9));
// IR-NEXT:         write<i32>(deref(read<ptr<i32>>(%[[VALUE_p_4]]) [sequencing="operand#4.0"]), read<i32>(%[[VALUE8]]) [sequencing="operand#4.1"]) [statement_sequencing="store#4"];
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_arguments:[0-9]+]] @arguments(%[[VALUE_p_5:[0-9]+]] p: ptr<i32>, %[[VALUE_q_5:[0-9]+]] q: ptr<i32>) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         let %[[VALUE12:[0-9]+]]: ptr<i32> [synthetic] = read<ptr<i32>>(%[[VALUE_p_5]]) [statement_sequencing="operand#5.0 begin#5"];
// IR-NEXT:         let %[[VALUE13:[0-9]+]]: i32 [synthetic] = read<i32>(deref(read<ptr<i32>>(%[[VALUE12]]))) [statement_sequencing="operand#5.0"];
// IR-NEXT:         let %[[VALUE14:[0-9]+]]: i32 [synthetic] = add<i32, overflow=ub>(read<i32>(%[[VALUE13]]), const<i32>(1)) [statement_sequencing="operand#5.0"];
// IR-NEXT:         write<i32>(deref(read<ptr<i32>>(%[[VALUE12]])), read<i32>(%[[VALUE14]])) [statement_sequencing="operand#5.0"];
// IR-NEXT:         let %[[VALUE15:[0-9]+]]: ptr<i32> [synthetic] = read<ptr<i32>>(%[[VALUE_q_5]]) [statement_sequencing="operand#5.1"];
// IR-NEXT:         let %[[VALUE16:[0-9]+]]: i32 [synthetic] = read<i32>(deref(read<ptr<i32>>(%[[VALUE15]]))) [statement_sequencing="operand#5.1"];
// IR-NEXT:         let %[[VALUE17:[0-9]+]]: i32 [synthetic] = add<i32, overflow=ub>(read<i32>(%[[VALUE16]]), const<i32>(1)) [statement_sequencing="operand#5.1"];
// IR-NEXT:         write<i32>(deref(read<ptr<i32>>(%[[VALUE15]])), read<i32>(%[[VALUE17]])) [statement_sequencing="operand#5.1"];
// IR-NEXT:         return call<i32, signature=fn(i32, i32) -> i32>(%[[VALUE_f]], read<i32>(%[[VALUE13]]) [sequencing="operand#5.0"], read<i32>(%[[VALUE16]]) [sequencing="operand#5.1"]);
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_builtin:[0-9]+]] @builtin(%[[VALUE_p_6:[0-9]+]] p: ptr<i32>, %[[VALUE_q_6:[0-9]+]] q: ptr<i32>) -> void [linkage=external] [fallthrough=ret_void] {
// IR-NEXT:         let %[[VALUE18:[0-9]+]]: i32 [synthetic] = update<i32, result=old, atomic=seq_cst>(deref(read<ptr<i32>>(%[[VALUE_q_6]])), add<i32, overflow=wrap>(old<i32>, const<i32>(1))) [sequencing="call"] [statement_sequencing="completed#6 operand#6.1 begin#6"];
// IR-NEXT:         write<i32>(deref(read<ptr<i32>>(%[[VALUE_p_6]]) [sequencing="operand#6.0"]), read<i32>(%[[VALUE18]]) [sequencing="completed#6 operand#6.1"]) [statement_sequencing="store#6"];
// IR-NEXT:     }
// IR-NEXT: }
// SLATE-FILECHECK-END IR
