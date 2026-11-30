int g(int);
void take(int **);
int *shared;

int unchanged(int *from) {
  int *p = from + 1;
  int r = *p += 5;
  return r;
}

int reassigned(int *from) {
  int *p = from + 1;
  int r = *p++ += 5;
  return r + *p;
}

int address_taken(int *from) {
  int *p = from;
  take(&p);
  int r = (*p)++;
  return r;
}

int global_source(void) {
  int r = (*shared)++;
  return r;
}

int chained(int x) {
  int a, b, c;
  a = b = c = g(x);
  return a + b + c;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK-LABEL: {{^}}fn %{{[0-9]+}} @unchanged(%{{[0-9]+}} from: ptr<i32>) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// CHECK-NEXT:     let %[[V_P:[0-9]+]] p: ptr<i32> [storage=automatic] = ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(read<ptr<i32>>(%[[V_FROM:[0-9]+]]), const<i32>(1));
// CHECK-NEXT:     let %[[V_R:[0-9]+]] r: i32 [storage=automatic];
// CHECK-NEXT:     let %[[V0:[0-9]+]]: i32 [synthetic] = read<i32>(deref(read<ptr<i32>>(%[[V_P]])));
// CHECK-NEXT:     let %[[V1:[0-9]+]]: i32 [synthetic] = add<i32, overflow=ub>(read<i32>(%[[V0]]), const<i32>(5));
// CHECK-NEXT:     write<i32>(deref(read<ptr<i32>>(%[[V_P]])), read<i32>(%[[V1]]));
// CHECK-NEXT:     write<i32>(%[[V_R]], read<i32>(%[[V1]]));
// CHECK-NEXT:     return read<i32>(%[[V_R]]);
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn %{{[0-9]+}} @reassigned(%{{[0-9]+}} from: ptr<i32>) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// CHECK-NEXT:     let %[[V_P:[0-9]+]] p: ptr<i32> [storage=automatic] = ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(read<ptr<i32>>(%[[V_FROM:[0-9]+]]), const<i32>(1));
// CHECK-NEXT:     let %[[V_R:[0-9]+]] r: i32 [storage=automatic];
// CHECK-NEXT:     let %[[V0:[0-9]+]]: ptr<i32> [synthetic] = read<ptr<i32>>(%[[V_P]]);
// CHECK-NEXT:     let %[[V1:[0-9]+]]: ptr<i32> [synthetic] = ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(read<ptr<i32>>(%[[V0]]), const<i32>(1));
// CHECK-NEXT:     write<ptr<i32>>(%[[V_P]], read<ptr<i32>>(%[[V1]]));
// CHECK-NEXT:     let %[[V2:[0-9]+]]: i32 [synthetic] = read<i32>(deref(read<ptr<i32>>(%[[V0]])));
// CHECK-NEXT:     let %[[V3:[0-9]+]]: i32 [synthetic] = add<i32, overflow=ub>(read<i32>(%[[V2]]), const<i32>(5));
// CHECK-NEXT:     write<i32>(deref(read<ptr<i32>>(%[[V0]])), read<i32>(%[[V3]]));
// CHECK-NEXT:     write<i32>(%[[V_R]], read<i32>(%[[V3]]));
// CHECK-NEXT:     return add<i32, overflow=ub>(read<i32>(%[[V_R]]), read<i32>(deref(read<ptr<i32>>(%[[V_P]]))));
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn %{{[0-9]+}} @address_taken(%{{[0-9]+}} from: ptr<i32>) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// CHECK-NEXT:     let %[[V_P:[0-9]+]] p: ptr<i32> [storage=automatic] = read<ptr<i32>>(%[[V_FROM:[0-9]+]]);
// CHECK-NEXT:     call<void, signature=fn(ptr<ptr<i32>>) -> void>(%[[V0:[0-9]+]], addr_of<ptr<ptr<i32>>>(%[[V_P]]));
// CHECK-NEXT:     let %[[V_R:[0-9]+]] r: i32 [storage=automatic];
// CHECK-NEXT:     let %[[V1:[0-9]+]]: ptr<i32> [synthetic] = read<ptr<i32>>(%[[V_P]]);
// CHECK-NEXT:     let %[[V2:[0-9]+]]: i32 [synthetic] = read<i32>(deref(read<ptr<i32>>(%[[V1]])));
// CHECK-NEXT:     let %[[V3:[0-9]+]]: i32 [synthetic] = add<i32, overflow=ub>(read<i32>(%[[V2]]), const<i32>(1));
// CHECK-NEXT:     write<i32>(deref(read<ptr<i32>>(%[[V1]])), read<i32>(%[[V3]]));
// CHECK-NEXT:     write<i32>(%[[V_R]], read<i32>(%[[V2]]));
// CHECK-NEXT:     return read<i32>(%[[V_R]]);
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn %{{[0-9]+}} @global_source() -> i32 [linkage=external] [fallthrough=ub_if_used] {
// CHECK-NEXT:     let %[[V_R:[0-9]+]] r: i32 [storage=automatic];
// CHECK-NEXT:     let %[[V0:[0-9]+]]: ptr<i32> [synthetic] = read<ptr<i32>>(%[[V1:[0-9]+]]);
// CHECK-NEXT:     let %[[V2:[0-9]+]]: i32 [synthetic] = read<i32>(deref(read<ptr<i32>>(%[[V0]])));
// CHECK-NEXT:     let %[[V3:[0-9]+]]: i32 [synthetic] = add<i32, overflow=ub>(read<i32>(%[[V2]]), const<i32>(1));
// CHECK-NEXT:     write<i32>(deref(read<ptr<i32>>(%[[V0]])), read<i32>(%[[V3]]));
// CHECK-NEXT:     write<i32>(%[[V_R]], read<i32>(%[[V2]]));
// CHECK-NEXT:     return read<i32>(%[[V_R]]);
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn %{{[0-9]+}} @chained(%{{[0-9]+}} x: i32) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// CHECK-NEXT:     let %[[V_A:[0-9]+]] a: i32 [storage=automatic];
// CHECK-NEXT:     let %[[V_B:[0-9]+]] b: i32 [storage=automatic];
// CHECK-NEXT:     let %[[V_C:[0-9]+]] c: i32 [storage=automatic];
// CHECK-NEXT:     let %[[V0:[0-9]+]]: i32 [synthetic] = call<i32, signature=fn(i32) -> i32>(%[[V1:[0-9]+]], read<i32>(%[[V_X:[0-9]+]]));
// CHECK-NEXT:     write<i32>(%[[V_C]], read<i32>(%[[V0]]));
// CHECK-NEXT:     write<i32>(%[[V_B]], read<i32>(%[[V0]]));
// CHECK-NEXT:     write<i32>(%[[V_A]], read<i32>(%[[V0]]));
// CHECK-NEXT:     return add<i32, overflow=ub>(add<i32, overflow=ub>(read<i32>(%[[V_A]]), read<i32>(%[[V_B]])), read<i32>(%[[V_C]]));
// CHECK: {{^}}}
// SLATE-FILECHECK-END
