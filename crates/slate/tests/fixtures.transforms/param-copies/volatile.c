int g(int);

void removed(volatile int *flag) { *flag += 1; }

void reassigned(volatile int *flag, volatile int *next) {
  *flag += 1;
  flag = next;
  *flag += 2;
}

void address_taken(volatile int *flag, volatile int ***slot) {
  *slot = &flag;
  *flag += g(1);
}

void local_source(volatile int *flag) {
  volatile int *local = flag;
  *local += 1;
}

int old_value(int n) {
  int before = n++;
  return before + n;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK-LABEL: {{^}}fn %{{[0-9]+}} @removed(%{{[0-9]+}} flag: ptr<volatile i32>) -> void [linkage=external] [fallthrough=ret_void] {
// CHECK-NEXT:     let %[[V0:[0-9]+]]: i32 [synthetic] = read<i32, volatile>(deref(read<ptr<volatile i32>>(%[[V_FLAG:[0-9]+]])));
// CHECK-NEXT:     let %[[V1:[0-9]+]]: i32 [synthetic] = add<i32, overflow=ub>(read<i32>(%[[V0]]), const<i32>(1));
// CHECK-NEXT:     write<i32, volatile>(deref(read<ptr<volatile i32>>(%[[V_FLAG]])), read<i32>(%[[V1]]));
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn %{{[0-9]+}} @reassigned(%{{[0-9]+}} flag: ptr<volatile i32>, %{{[0-9]+}} next: ptr<volatile i32>) -> void [linkage=external] [fallthrough=ret_void] {
// CHECK-NEXT:     let %[[V0:[0-9]+]]: ptr<volatile i32> [synthetic] = read<ptr<volatile i32>>(%[[V_FLAG:[0-9]+]]);
// CHECK-NEXT:     let %[[V1:[0-9]+]]: i32 [synthetic] = read<i32, volatile>(deref(read<ptr<volatile i32>>(%[[V0]])));
// CHECK-NEXT:     let %[[V2:[0-9]+]]: i32 [synthetic] = add<i32, overflow=ub>(read<i32>(%[[V1]]), const<i32>(1));
// CHECK-NEXT:     write<i32, volatile>(deref(read<ptr<volatile i32>>(%[[V0]])), read<i32>(%[[V2]]));
// CHECK-NEXT:     write<ptr<volatile i32>>(%[[V_FLAG]], read<ptr<volatile i32>>(%[[V_NEXT:[0-9]+]]));
// CHECK-NEXT:     let %[[V3:[0-9]+]]: ptr<volatile i32> [synthetic] = read<ptr<volatile i32>>(%[[V_FLAG]]);
// CHECK-NEXT:     let %[[V4:[0-9]+]]: i32 [synthetic] = read<i32, volatile>(deref(read<ptr<volatile i32>>(%[[V3]])));
// CHECK-NEXT:     let %[[V5:[0-9]+]]: i32 [synthetic] = add<i32, overflow=ub>(read<i32>(%[[V4]]), const<i32>(2));
// CHECK-NEXT:     write<i32, volatile>(deref(read<ptr<volatile i32>>(%[[V3]])), read<i32>(%[[V5]]));
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn %{{[0-9]+}} @address_taken(%{{[0-9]+}} flag: ptr<volatile i32>, %{{[0-9]+}} slot: ptr<ptr<ptr<volatile i32>>>) -> void [linkage=external] [fallthrough=ret_void] {
// CHECK-NEXT:     write<ptr<ptr<volatile i32>>>(deref(read<ptr<ptr<ptr<volatile i32>>>>(%[[V_SLOT:[0-9]+]])), addr_of<ptr<ptr<volatile i32>>>(%[[V_FLAG:[0-9]+]]));
// CHECK-NEXT:     let %[[V0:[0-9]+]]: i32 [synthetic] = call<i32, signature=fn(i32) -> i32>(%[[V1:[0-9]+]], const<i32>(1));
// CHECK-NEXT:     let %[[V2:[0-9]+]]: ptr<volatile i32> [synthetic] = read<ptr<volatile i32>>(%[[V_FLAG]]);
// CHECK-NEXT:     let %[[V3:[0-9]+]]: i32 [synthetic] = read<i32, volatile>(deref(read<ptr<volatile i32>>(%[[V2]])));
// CHECK-NEXT:     let %[[V4:[0-9]+]]: i32 [synthetic] = add<i32, overflow=ub>(read<i32>(%[[V3]]), read<i32>(%[[V0]]));
// CHECK-NEXT:     write<i32, volatile>(deref(read<ptr<volatile i32>>(%[[V2]])), read<i32>(%[[V4]]));
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn %{{[0-9]+}} @local_source(%{{[0-9]+}} flag: ptr<volatile i32>) -> void [linkage=external] [fallthrough=ret_void] {
// CHECK-NEXT:     let %[[V_LOCAL:[0-9]+]] local: ptr<volatile i32> [storage=automatic] = read<ptr<volatile i32>>(%[[V_FLAG:[0-9]+]]);
// CHECK-NEXT:     let %[[V0:[0-9]+]]: ptr<volatile i32> [synthetic] = read<ptr<volatile i32>>(%[[V_LOCAL]]);
// CHECK-NEXT:     let %[[V1:[0-9]+]]: i32 [synthetic] = read<i32, volatile>(deref(read<ptr<volatile i32>>(%[[V0]])));
// CHECK-NEXT:     let %[[V2:[0-9]+]]: i32 [synthetic] = add<i32, overflow=ub>(read<i32>(%[[V1]]), const<i32>(1));
// CHECK-NEXT:     write<i32, volatile>(deref(read<ptr<volatile i32>>(%[[V0]])), read<i32>(%[[V2]]));
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn %{{[0-9]+}} @old_value(%{{[0-9]+}} n: i32) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// CHECK-NEXT:     let %[[V_BEFORE:[0-9]+]] before: i32 [storage=automatic];
// CHECK-NEXT:     let %[[V0:[0-9]+]]: i32 [synthetic] = read<i32>(%[[V_N:[0-9]+]]);
// CHECK-NEXT:     let %[[V1:[0-9]+]]: i32 [synthetic] = add<i32, overflow=ub>(read<i32>(%[[V0]]), const<i32>(1));
// CHECK-NEXT:     write<i32>(%[[V_N]], read<i32>(%[[V1]]));
// CHECK-NEXT:     write<i32>(%[[V_BEFORE]], read<i32>(%[[V0]]));
// CHECK-NEXT:     return add<i32, overflow=ub>(read<i32>(%[[V_BEFORE]]), read<i32>(%[[V_N]]));
// CHECK: {{^}}}
// SLATE-FILECHECK-END
