int   count;
void *saved;

void pointer_cast(void *p) {
    saved = (int (*)[++count])p;
}

void discarded(void) {
    (void)(int (*)[++count])saved;
}

int parameter_bound(int length, int values[length++]) {
    return length + values[0];
}

void volatile_bound(volatile int *n) {
    saved = (int (*)[*n])saved;
}

void *stride(void *p) {
    return (int (*)[++count])p + 1;
}

unsigned long size(void) {
    return sizeof(int[++count]);
}

int storage(int n) {
    int values[n++];
    values[0] = n;
    return values[0];
}

int alias(int n) {
    typedef int Row[n++];
    Row *row = saved;
    return row == saved ? n : 0;
}

int parameter_type(int n, int (*rows)[n++]) {
    return n + (*rows)[0];
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK-LABEL: {{^}}fn %{{[0-9]+}} @pointer_cast(%{{[0-9]+}} p: ptr<void>) -> void [linkage=external] [fallthrough=ret_void] {
// CHECK-NEXT:     write<i32>(%[[V0:[0-9]+]], add<i32, overflow=ub>(read<i32>(%[[V0]]), const<i32>(1)));
// CHECK-NEXT:     write<ptr<void>>(%[[V1:[0-9]+]], pointer_cast<ptr<void>, reason=assign>(pointer_cast<ptr<vla<i32, *>>, reason=explicit>(read<ptr<void>>(%[[V_P:[0-9]+]]))));
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn %{{[0-9]+}} @discarded() -> void [linkage=external] [fallthrough=ret_void] {
// CHECK-NEXT:     write<i32>(%[[V0:[0-9]+]], add<i32, overflow=ub>(read<i32>(%[[V0]]), const<i32>(1)));
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn %{{[0-9]+}} @parameter_bound(%{{[0-9]+}} length: i32, %{{[0-9]+}} values: ptr<i32> [array=*]) -> i32 [linkage=external] [fallthrough=ub_if_used] [c="int(int, int[*])"] {
// CHECK-NEXT:     write<i32>(%[[V_LENGTH:[0-9]+]], add<i32, overflow=ub>(read<i32>(%[[V_LENGTH]]), const<i32>(1)));
// CHECK-NEXT:     return add<i32, overflow=ub>(read<i32>(%[[V_LENGTH]]), read<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(read<ptr<i32>>(%[[V_VALUES:[0-9]+]]), const<i32>(0)))));
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn %{{[0-9]+}} @volatile_bound(%{{[0-9]+}} n: ptr<volatile i32>) -> void [linkage=external] [fallthrough=ret_void] {
// CHECK-NEXT:     let %[[V0:[0-9]+]]: u64 [synthetic] = reinterpret<u64, reason=assign, fits=unknown>(widen<i64, reason=assign>(read<i32, volatile>(deref(read<ptr<volatile i32>>(%[[V_N:[0-9]+]]))))) [c="__size_t"];
// CHECK-NEXT:     write<ptr<void>>(%[[V1:[0-9]+]], pointer_cast<ptr<void>, reason=assign>(pointer_cast<ptr<vla<i32, %[[V0]]>>, reason=explicit>(read<ptr<void>>(%[[V1]]))));
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn %{{[0-9]+}} @stride(%{{[0-9]+}} p: ptr<void>) -> ptr<void> [linkage=external] [fallthrough=ub_if_used] {
// CHECK-NEXT:     let %[[V0:[0-9]+]]: i32 [synthetic] = add<i32, overflow=ub>(read<i32>(%[[V1:[0-9]+]]), const<i32>(1));
// CHECK-NEXT:     write<i32>(%[[V1]], read<i32>(%[[V0]]));
// CHECK-NEXT:     let %[[V2:[0-9]+]]: u64 [synthetic] = reinterpret<u64, reason=assign, fits=unknown>(widen<i64, reason=assign>(read<i32>(%[[V0]]))) [c="__size_t"];
// CHECK-NEXT:     return pointer_cast<ptr<void>, reason=return>(ptr_offset<ptr<vla<i32, %[[V2]]>>, subtract=false, element=vla<i32, %[[V2]]>, overflow=ub>(pointer_cast<ptr<vla<i32, %[[V2]]>>, reason=explicit>(read<ptr<void>>(%[[V_P:[0-9]+]])), const<i32>(1)));
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn %{{[0-9]+}} @size() -> u64 [linkage=external] [fallthrough=ub_if_used] {
// CHECK-NEXT:     let %[[V0:[0-9]+]]: i32 [synthetic] = add<i32, overflow=ub>(read<i32>(%[[V1:[0-9]+]]), const<i32>(1));
// CHECK-NEXT:     write<i32>(%[[V1]], read<i32>(%[[V0]]));
// CHECK-NEXT:     return reinterpret<u64, reason=return>(mul<u64, overflow=wrap>(reinterpret<u64, reason=assign, fits=unknown>(widen<i64, reason=assign>(read<i32>(%[[V0]]))) [c="__size_t"], const<u64>(4) [c="__size_t"]));
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn %{{[0-9]+}} @storage(%{{[0-9]+}} n: i32) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// CHECK-NEXT:     let %[[V0:[0-9]+]]: i32 [synthetic] = read<i32>(%[[V_N:[0-9]+]]);
// CHECK-NEXT:     write<i32>(%[[V_N]], add<i32, overflow=ub>(read<i32>(%[[V0]]), const<i32>(1)));
// CHECK-NEXT:     let %[[V1:[0-9]+]]: u64 [synthetic] = reinterpret<u64, reason=assign, fits=unknown>(widen<i64, reason=assign>(read<i32>(%[[V0]]))) [c="__size_t"];
// CHECK-NEXT:     let %[[V_VALUES:[0-9]+]] values: vla<i32, %[[V1]]> [storage=automatic];
// CHECK-NEXT:     write<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(array_decay<ptr<i32>, length=None>(%[[V_VALUES]]), const<i32>(0))), read<i32>(%[[V_N]]));
// CHECK-NEXT:     return read<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(array_decay<ptr<i32>, length=None>(%[[V_VALUES]]), const<i32>(0))));
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn %{{[0-9]+}} @alias(%{{[0-9]+}} n: i32) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// CHECK-NEXT:     let %[[V0:[0-9]+]]: i32 [synthetic] = read<i32>(%[[V_N:[0-9]+]]);
// CHECK-NEXT:     write<i32>(%[[V_N]], add<i32, overflow=ub>(read<i32>(%[[V0]]), const<i32>(1)));
// CHECK-NEXT:     let %[[V1:[0-9]+]]: u64 [synthetic] = reinterpret<u64, reason=assign, fits=unknown>(widen<i64, reason=assign>(read<i32>(%[[V0]]))) [c="__size_t"];
// CHECK-NEXT:     let %[[V_ROW:[0-9]+]] row: ptr<vla<i32, %[[V1]]>> [storage=automatic] = pointer_cast<ptr<vla<i32, %[[V1]]>>, reason=assign>(read<ptr<void>>(%[[V2:[0-9]+]])) [c="Row *"] [c="Row *"];
// CHECK-NEXT:     return conditional<i32>(eq<ptr<vla<i32, %[[V1]]>>>(read<ptr<vla<i32, %[[V1]]>>>(%[[V_ROW]]) [c="Row *"], pointer_cast<ptr<vla<i32, %[[V1]]>>, reason=usual_arith>(read<ptr<void>>(%[[V2]])) [c="Row *"]), read<i32>(%[[V_N]]), const<i32>(0));
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn %{{[0-9]+}} @parameter_type(%{{[0-9]+}} n: i32, %{{[0-9]+}} rows: ptr<vla<i32, %{{[0-9]+}}>>) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// CHECK-NEXT:     let %[[V0:[0-9]+]]: i32 [synthetic] = read<i32>(%[[V_N:[0-9]+]]);
// CHECK-NEXT:     write<i32>(%[[V_N]], add<i32, overflow=ub>(read<i32>(%[[V0]]), const<i32>(1)));
// CHECK-NEXT:     let %[[V1:[0-9]+]]: u64 [synthetic] = reinterpret<u64, reason=assign, fits=unknown>(widen<i64, reason=assign>(read<i32>(%[[V0]]))) [c="__size_t"];
// CHECK-NEXT:     return add<i32, overflow=ub>(read<i32>(%[[V_N]]), read<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(array_decay<ptr<i32>, length=None>(deref(read<ptr<vla<i32, %[[V1]]>>>(%[[V_ROWS:[0-9]+]]))), const<i32>(0)))));
// CHECK: {{^}}}
// SLATE-FILECHECK-END
