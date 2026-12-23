// SLATE-TRANSFORM-ARGS --flavor=gcc
#define BIG __attribute__((scalar_storage_order("big-endian")))
#define GET(p) ((p)->i)

struct plain { int own; };
struct BIG record {
  int i;
  char c;
  short a[2][2];
  void *p;
  _Complex float z;
  struct plain n;
  unsigned bits : 5;
};

int reads(struct record *r, int k) {
  return r->i + r->c + r->a[k][1] + (r->p != 0) + r->n.own + r->bits + GET(r);
}

void writes(struct record *r, int k) {
  r->i = 5;
  r->i = 0;
  r->c = 5;
  r->a[1][k] = k;
  r->p = r;
  r->bits = 3;
  __real__ r->z = 1;
}

int updates(struct record *r, int *q, int k) {
  r->i += 2;
  r->a[0][k]++;
  q[r->i++] = k;
  *q = r->i = k;
  return ++r->i;
}

struct record values(int k) {
  struct record r = {.i = k, .c = 2, .a = {{1, k}}, .n = {3}, .bits = 4};
  return r;
}

struct BIG text { unsigned short narrow[3]; int wide[2]; char bytes[3]; };

struct text strings(void) {
  struct text t = {u"ab", L"c", "de"};
  return t;
}

short through_pointer(struct record *r) {
  short *raw = r->a[0];
  return raw[1];
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK-LABEL: {{^}}fn %{{[0-9]+}} @reads(%{{[0-9]+}} r: ptr<@type{{[0-9]+}}>, %{{[0-9]+}} k: i32) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// CHECK-NEXT:     return add<i32, overflow=ub>(add<i32, overflow=ub>(add<i32, overflow=ub>(add<i32, overflow=ub>(add<i32, overflow=ub>(add<i32, overflow=ub>(bswap<i32>(read<i32>(field0(deref(read<ptr<@type[[T0:[0-9]+]]>>(%[[V_R:[0-9]+]]))))), widen<i32, reason=promotion>(read<i8>(field1(deref(read<ptr<@type[[T0]]>>(%[[V_R]])))))), widen<i32, reason=promotion>(bswap<i16>(read<i16>(deref(ptr_offset<ptr<i16>, subtract=false, element=i16, overflow=ub>(array_decay<ptr<i16>, length=Some(2)>(deref(ptr_offset<ptr<array<i16, 2>>, subtract=false, element=array<i16, 2>, overflow=ub>(array_decay<ptr<array<i16, 2>>, length=Some(2)>(field2(deref(read<ptr<@type[[T0]]>>(%[[V_R]])))), read<i32>(%[[V_K:[0-9]+]])))), const<i32>(1))))))), from_bool<i32, reason=promotion>(ne<ptr<void>>(read<ptr<void>>(field3(deref(read<ptr<@type[[T0]]>>(%[[V_R]])))), null<ptr<void>>))), read<i32>(field0(field5(deref(read<ptr<@type[[T0]]>>(%[[V_R]])))))), reinterpret<i32, reason=promotion, fits=unknown>(read<u32>(bitfield6<unit=0, bytes=36..37, bits=0..5>(deref(read<ptr<@type[[T0]]>>(%[[V_R]])))))), bswap<i32>(read<i32>(field0(deref(read<ptr<@type[[T0]]>>(%[[V_R]]))))));
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn %{{[0-9]+}} @writes(%{{[0-9]+}} r: ptr<@type{{[0-9]+}}>, %{{[0-9]+}} k: i32) -> void [linkage=external] [fallthrough=ret_void] {
// CHECK-NEXT:     write<i32>(field0(deref(read<ptr<@type[[T0:[0-9]+]]>>(%[[V_R:[0-9]+]]))), bswap<i32>(const<i32>(5)));
// CHECK-NEXT:     write<i32>(field0(deref(read<ptr<@type[[T0]]>>(%[[V_R]]))), const<i32>(0));
// CHECK-NEXT:     write<i8>(field1(deref(read<ptr<@type[[T0]]>>(%[[V_R]]))), truncate<i8, reason=assign, fits=always>(const<i32>(5)));
// CHECK-NEXT:     write<i16>(deref(ptr_offset<ptr<i16>, subtract=false, element=i16, overflow=ub>(array_decay<ptr<i16>, length=Some(2)>(deref(ptr_offset<ptr<array<i16, 2>>, subtract=false, element=array<i16, 2>, overflow=ub>(array_decay<ptr<array<i16, 2>>, length=Some(2)>(field2(deref(read<ptr<@type[[T0]]>>(%[[V_R]])))), const<i32>(1)))), read<i32>(%[[V_K:[0-9]+]]))), bswap<i16>(truncate<i16, reason=assign, fits=unknown>(read<i32>(%[[V_K]]))));
// CHECK-NEXT:     write<ptr<void>>(field3(deref(read<ptr<@type[[T0]]>>(%[[V_R]]))), pointer_cast<ptr<void>, reason=assign>(read<ptr<@type[[T0]]>>(%[[V_R]])));
// CHECK-NEXT:     write<u32>(bitfield6<unit=0, bytes=36..37, bits=0..5>(deref(read<ptr<@type[[T0]]>>(%[[V_R]]))), reinterpret<u32, reason=assign, fits=always>(const<i32>(3)));
// CHECK-NEXT:     write<f32>(real(field4(deref(read<ptr<@type[[T0]]>>(%[[V_R]])))), bswap<f32>(int_to_float<f32, reason=assign, exact=false, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn %{{[0-9]+}} @updates(%{{[0-9]+}} r: ptr<@type{{[0-9]+}}>, %{{[0-9]+}} q: ptr<i32>, %{{[0-9]+}} k: i32) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// CHECK-NEXT:     update<i32, result=new>(field0(deref(read<ptr<@type[[T0:[0-9]+]]>>(%[[V_R:[0-9]+]]))), bswap<i32>(add<i32, overflow=ub>(bswap<i32>(old<i32>), const<i32>(2))));
// CHECK-NEXT:     update<i16, result=new>(deref(ptr_offset<ptr<i16>, subtract=false, element=i16, overflow=ub>(array_decay<ptr<i16>, length=Some(2)>(deref(ptr_offset<ptr<array<i16, 2>>, subtract=false, element=array<i16, 2>, overflow=ub>(array_decay<ptr<array<i16, 2>>, length=Some(2)>(field2(deref(read<ptr<@type[[T0]]>>(%[[V_R]])))), const<i32>(0)))), read<i32>(%[[V_K:[0-9]+]]))), bswap<i16>(truncate<i16, reason=assign, fits=unknown>(add<i32, overflow=ub>(widen<i32, reason=promotion>(bswap<i16>(old<i16>)), const<i32>(1)))));
// CHECK-NEXT:     let %[[V1:[0-9]+]]: ptr<@type[[T0]]> [synthetic] = read<ptr<@type[[T0]]>>(%[[V_R]]);
// CHECK-NEXT:     let %[[V2:[0-9]+]]: i32 [synthetic] = bswap<i32>(read<i32>(field0(deref(read<ptr<@type[[T0]]>>(%[[V1]])))));
// CHECK-NEXT:     let %[[V3:[0-9]+]]: i32 [synthetic] = add<i32, overflow=ub>(read<i32>(%[[V2]]), const<i32>(1));
// CHECK-NEXT:     write<i32>(field0(deref(read<ptr<@type[[T0]]>>(%[[V1]]))), bswap<i32>(read<i32>(%[[V3]])));
// CHECK-NEXT:     write<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(read<ptr<i32>>(%[[V_Q:[0-9]+]]), read<i32>(%[[V2]]))), read<i32>(%[[V_K]]));
// CHECK-NEXT:     let %[[V4:[0-9]+]]: i32 [synthetic] = read<i32>(%[[V_K]]);
// CHECK-NEXT:     write<i32>(field0(deref(read<ptr<@type[[T0]]>>(%[[V_R]]))), bswap<i32>(read<i32>(%[[V4]])));
// CHECK-NEXT:     write<i32>(deref(read<ptr<i32>>(%[[V_Q]])), read<i32>(%[[V4]]));
// CHECK-NEXT:     let %[[V5:[0-9]+]]: ptr<@type[[T0]]> [synthetic] = read<ptr<@type[[T0]]>>(%[[V_R]]);
// CHECK-NEXT:     let %[[V6:[0-9]+]]: i32 [synthetic] = bswap<i32>(read<i32>(field0(deref(read<ptr<@type[[T0]]>>(%[[V5]])))));
// CHECK-NEXT:     let %[[V7:[0-9]+]]: i32 [synthetic] = add<i32, overflow=ub>(read<i32>(%[[V6]]), const<i32>(1));
// CHECK-NEXT:     write<i32>(field0(deref(read<ptr<@type[[T0]]>>(%[[V5]]))), bswap<i32>(read<i32>(%[[V7]])));
// CHECK-NEXT:     return read<i32>(%[[V7]]);
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn %{{[0-9]+}} @values(%{{[0-9]+}} k: i32) -> @type{{[0-9]+}} [linkage=external] [abi=sysv64(scalar) -> native_c] [fallthrough=ub_if_used] {
// CHECK-NEXT:     let %[[V_R:[0-9]+]] r: @type[[T0:[0-9]+]] [storage=automatic] = aggregate<@type[[T0]], zero_fill=true>(field0 = bswap<i32>(read<i32>(%[[V_K:[0-9]+]])), field1 = truncate<i8, reason=assign, fits=always>(const<i32>(2)), field2 = aggregate<array<array<i16, 2>, 2>, zero_fill=true>(index0 = aggregate<array<i16, 2>, zero_fill=false>(index0 = bswap<i16>(truncate<i16, reason=assign, fits=always>(const<i32>(1))), index1 = bswap<i16>(truncate<i16, reason=assign, fits=unknown>(read<i32>(%[[V_K]]))))), field5 = aggregate<@type[[T1:[0-9]+]], zero_fill=false>(field0 = const<i32>(3)), field6 = reinterpret<u32, reason=assign, fits=always>(const<i32>(4)));
// CHECK-NEXT:     return copy<@type[[T0]], reason=return>(read<@type[[T0]]>(%[[V_R]]));
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn %{{[0-9]+}} @strings() -> @type{{[0-9]+}} [linkage=external] [abi=sysv64() -> native_c] [fallthrough=ub_if_used] {
// CHECK-NEXT:     let %[[V_T:[0-9]+]] t: @type[[T0:[0-9]+]] [storage=automatic] = aggregate<@type[[T0]], zero_fill=false>(field0 = code_units<array<u16, 3>>([24832, 25088, 0]), field1 = code_units<array<i32, 2>>([1660944384, 0]), field2 = code_units<array<i8, 3>>([100, 101, 0]));
// CHECK-NEXT:     return copy<@type[[T0]], reason=return>(read<@type[[T0]]>(%[[V_T]]));
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn %{{[0-9]+}} @through_pointer(%{{[0-9]+}} r: ptr<@type{{[0-9]+}}>) -> i16 [linkage=external] [fallthrough=ub_if_used] {
// CHECK-NEXT:     let %[[V_RAW:[0-9]+]] raw: ptr<i16> [storage=automatic] = array_decay<ptr<i16>, length=Some(2)>(deref(ptr_offset<ptr<array<i16, 2>>, subtract=false, element=array<i16, 2>, overflow=ub>(array_decay<ptr<array<i16, 2>>, length=Some(2)>(field2(deref(read<ptr<@type[[T0:[0-9]+]]>>(%[[V_R:[0-9]+]])))), const<i32>(0))));
// CHECK-NEXT:     return read<i16>(deref(ptr_offset<ptr<i16>, subtract=false, element=i16, overflow=ub>(read<ptr<i16>>(%[[V_RAW]]), const<i32>(1))));
// CHECK: {{^}}}
// SLATE-FILECHECK-END
