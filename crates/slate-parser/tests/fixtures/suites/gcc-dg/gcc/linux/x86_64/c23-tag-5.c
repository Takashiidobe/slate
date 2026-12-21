/* { dg-do run }
 * { dg-options "-std=c23 -fpermissive" }
 */

// nesting and parameters

#define product_type(T, A, B) \
struct product_ ## T { A a ; B b ; }
#define sum_type(T, A, B) \
struct sum_ ## T { _Bool flag ; union { A a ; B b ; }; }

float foo1(product_type(iSfd_, int, sum_type(fd, float, double)) x)
{
	return x.b.a;
}

static void test1(void)
{
	product_type(iSfd_, int, sum_type(fd, float, double)) y = { 3, { 1, { .a = 1. } } };
	product_type(iSfd_, int, sum_type(fd, float, double)) z = y;
	product_type(iSfd_, int, sum_type(fd, float, double)) *zp = &y;
	float a = foo1(y);
	product_type(iSid_, int, sum_type(id, int, double)) *wp = &y; /* { dg-warning "incompatible pointer type" } */
	float b = foo1(y);
	product_type(iSid_, int, sum_type(id, int, double)) w = *wp;
	(void)a; (void)b; (void)z; (void)zp; (void)w; (void)wp;
}

int main()
{
	test1();
}


// SLATE-FILECHECK-ARGS -fpermissive
// SLATE-FILECHECK-STD DEFAULT c23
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
// DEFAULT-NEXT:     type @type[[TYPE_product_iSfd_:[0-9]+]] product_iSfd_ = struct {
// DEFAULT-NEXT:         field0 a: i32;
// DEFAULT-NEXT:         field1 b: @type[[TYPE_sum_fd:[0-9]+]];
// DEFAULT-NEXT:     } [size=24, align=8, offsets=[0, 8]];
// DEFAULT-NEXT:     type @type[[TYPE_sum_fd]] sum_fd = struct {
// DEFAULT-NEXT:         field0 flag: bool;
// DEFAULT-NEXT:         field1 <anonymous>: @type[[TYPE0:[0-9]+]];
// DEFAULT-NEXT:     } [size=16, align=8, offsets=[0, 8]];
// DEFAULT-NEXT:     type @type[[TYPE0]] = union {
// DEFAULT-NEXT:         field0 a: f32;
// DEFAULT-NEXT:         field1 b: f64;
// DEFAULT-NEXT:     } [size=8, align=8, offsets=[0, 0]];
// DEFAULT-NEXT:     type @type[[TYPE_product_iSfd__2:[0-9]+]] product_iSfd_ = struct {
// DEFAULT-NEXT:         field0 a: i32;
// DEFAULT-NEXT:         field1 b: @type[[TYPE_sum_fd_2:[0-9]+]];
// DEFAULT-NEXT:     } [size=24, align=8, offsets=[0, 8]];
// DEFAULT-NEXT:     type @type[[TYPE_sum_fd_2]] sum_fd = struct {
// DEFAULT-NEXT:         field0 flag: bool;
// DEFAULT-NEXT:         field1 <anonymous>: @type[[TYPE1:[0-9]+]];
// DEFAULT-NEXT:     } [size=16, align=8, offsets=[0, 8]];
// DEFAULT-NEXT:     type @type[[TYPE1]] = union {
// DEFAULT-NEXT:         field0 a: f32;
// DEFAULT-NEXT:         field1 b: f64;
// DEFAULT-NEXT:     } [size=8, align=8, offsets=[0, 0]];
// DEFAULT-NEXT:     type @type[[TYPE2:[0-9]+]] = union {
// DEFAULT-NEXT:         field0 a: f32;
// DEFAULT-NEXT:         field1 b: f64;
// DEFAULT-NEXT:     } [size=8, align=8, offsets=[0, 0]];
// DEFAULT-NEXT:     type @type[[TYPE3:[0-9]+]] = union {
// DEFAULT-NEXT:         field0 a: f32;
// DEFAULT-NEXT:         field1 b: f64;
// DEFAULT-NEXT:     } [size=8, align=8, offsets=[0, 0]];
// DEFAULT-NEXT:     type @type[[TYPE_product_iSid_:[0-9]+]] product_iSid_ = struct {
// DEFAULT-NEXT:         field0 a: i32;
// DEFAULT-NEXT:         field1 b: @type[[TYPE_sum_id:[0-9]+]];
// DEFAULT-NEXT:     } [size=24, align=8, offsets=[0, 8]];
// DEFAULT-NEXT:     type @type[[TYPE_sum_id]] sum_id = struct {
// DEFAULT-NEXT:         field0 flag: bool;
// DEFAULT-NEXT:         field1 <anonymous>: @type[[TYPE4:[0-9]+]];
// DEFAULT-NEXT:     } [size=16, align=8, offsets=[0, 8]];
// DEFAULT-NEXT:     type @type[[TYPE4]] = union {
// DEFAULT-NEXT:         field0 a: i32;
// DEFAULT-NEXT:         field1 b: f64;
// DEFAULT-NEXT:     } [size=8, align=8, offsets=[0, 0]];
// DEFAULT-NEXT:     type @type[[TYPE5:[0-9]+]] = union {
// DEFAULT-NEXT:         field0 a: i32;
// DEFAULT-NEXT:         field1 b: f64;
// DEFAULT-NEXT:     } [size=8, align=8, offsets=[0, 0]];
// DEFAULT-NEXT:     fn %[[VALUE_foo1:[0-9]+]] @foo1(%[[VALUE_x:[0-9]+]] x: @type[[TYPE_product_iSfd_]]) -> f32 [linkage=external] [abi=sysv64(native_c) -> scalar] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         return read<f32>(field0(field1(field1(%[[VALUE_x]]))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_test1:[0-9]+]] @test1() -> void [linkage=internal] [fallthrough=ret_void] {
// DEFAULT-NEXT:         let %[[VALUE_y:[0-9]+]] y: @type[[TYPE_product_iSfd__2]] [storage=automatic] = aggregate<@type[[TYPE_product_iSfd__2]], zero_fill=false>(field0 = const<i32>(3), field1 = aggregate<@type[[TYPE_sum_fd_2]], zero_fill=false>(field0 = ne<i32, reason=assign>(const<i32>(1), const<i32>(0)), field1 = aggregate<@type[[TYPE1]], zero_fill=false>(field0 = float_narrow<f32, reason=assign, rounding=nearest_even, exceptions=observable>(const<f64>(1.0)))));
// DEFAULT-NEXT:         let %[[VALUE_z:[0-9]+]] z: @type[[TYPE_product_iSfd__2]] [storage=automatic] = copy<@type[[TYPE_product_iSfd__2]], reason=assign>(read<@type[[TYPE_product_iSfd__2]]>(%[[VALUE_y]]));
// DEFAULT-NEXT:         let %[[VALUE_zp:[0-9]+]] zp: ptr<@type[[TYPE_product_iSfd__2]]> [storage=automatic] = addr_of<ptr<@type[[TYPE_product_iSfd__2]]>>(%[[VALUE_y]]);
// DEFAULT-NEXT:         let %[[VALUE_a:[0-9]+]] a: f32 [storage=automatic] = call<f32, signature=fn(@type[[TYPE_product_iSfd_]]) -> f32, abi=sysv64(native_c) -> scalar>(%[[VALUE_foo1]], copy<@type[[TYPE_product_iSfd_]], reason=arg>(read<@type[[TYPE_product_iSfd__2]]>(%[[VALUE_y]])));
// DEFAULT-NEXT:         let %[[VALUE_wp:[0-9]+]] wp: ptr<@type[[TYPE_product_iSid_]]> [storage=automatic] = pointer_cast<ptr<@type[[TYPE_product_iSid_]]>, reason=assign>(addr_of<ptr<@type[[TYPE_product_iSfd__2]]>>(%[[VALUE_y]]));
// DEFAULT-NEXT:         let %[[VALUE_b:[0-9]+]] b: f32 [storage=automatic] = call<f32, signature=fn(@type[[TYPE_product_iSfd_]]) -> f32, abi=sysv64(native_c) -> scalar>(%[[VALUE_foo1]], copy<@type[[TYPE_product_iSfd_]], reason=arg>(read<@type[[TYPE_product_iSfd__2]]>(%[[VALUE_y]])));
// DEFAULT-NEXT:         let %[[VALUE_w:[0-9]+]] w: @type[[TYPE_product_iSid_]] [storage=automatic] = copy<@type[[TYPE_product_iSid_]], reason=assign>(read<@type[[TYPE_product_iSid_]]>(deref(read<ptr<@type[[TYPE_product_iSid_]]>>(%[[VALUE_wp]]))));
// DEFAULT-NEXT:         read<f32>(%[[VALUE_a]]);
// DEFAULT-NEXT:         read<f32>(%[[VALUE_b]]);
// DEFAULT-NEXT:         read<@type[[TYPE_product_iSfd__2]]>(%[[VALUE_z]]);
// DEFAULT-NEXT:         read<ptr<@type[[TYPE_product_iSfd__2]]>>(%[[VALUE_zp]]);
// DEFAULT-NEXT:         read<@type[[TYPE_product_iSid_]]>(%[[VALUE_w]]);
// DEFAULT-NEXT:         read<ptr<@type[[TYPE_product_iSid_]]>>(%[[VALUE_wp]]);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_main:[0-9]+]] @main() -> i32 [linkage=external] [fallthrough=ret_zero] {
// DEFAULT-NEXT:         call<void, signature=fn() -> void>(%[[VALUE_test1]]);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
