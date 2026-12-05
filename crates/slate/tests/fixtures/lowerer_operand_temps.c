#include <limits.h>
#include <stdio.h>

struct flags {
    unsigned a : 3;
    int b : 5;
    unsigned c : 9;
    unsigned d : 4;
};

static struct flags shared = {1, 2, 3, 4};
static int calls;

static int bump(int *value) {
    *value += 10;
    return *value;
}

static int twice(int value) {
    calls++;
    return value * 2;
}

static void store(int value, int *out) {
    *out = value + 1;
}

static void store_first(int *out, int value) {
    *out += value;
}

static void store_float(float *out, float value) {
    *out += value;
}

static void store_between(int first, int *out, int last) {
    *out = first * 100 + last;
}

static void call_arguments(int x) {
    int out = 0;
    float scaled = 1.0f;
    store(twice(x) + x, &out);
    printf("%d\n", out);
    store_first(&out, out + x);
    printf("%d\n", out);
    store_between(twice(x), &out, out + 1);
    printf("%d\n", out);
    store_first(&out, (int)sizeof(struct flags));
    store_float(&scaled, 2.5f);
    printf("%d %.2f\n", out, scaled);
}

static void overflow(int a, unsigned b, long long c, unsigned long long d) {
    short narrow;
    unsigned char byte;
    unsigned word;
    long long wide;
    unsigned long long unsigned_wide;
    int status;
    status = __builtin_add_overflow(a, b, &narrow);
    printf("%d %d\n", status, narrow);
    status = __builtin_sub_overflow(b, a, &byte);
    printf("%d %d\n", status, byte);
    status = __builtin_mul_overflow(a, c, &word);
    printf("%d %u\n", status, word);
    status = __builtin_mul_overflow(c, d, &wide);
    printf("%d %lld\n", status, wide);
    status = __builtin_mul_overflow(d, d, &wide);
    printf("%d %lld\n", status, wide);
    status = __builtin_mul_overflow(c, c, &unsigned_wide);
    printf("%d %llu\n", status, unsigned_wide);
    status = __builtin_sub_overflow(d, c, &wide);
    printf("%d %lld\n", status, wide);
    status = __builtin_add_overflow(a, b, &a);
    printf("%d %d\n", status, a);
}

static void bit_builtins(int x, unsigned y) {
    int self = x;
    printf("%d %d\n", __builtin_ffs(x), __builtin_clrsb(x));
    printf("%d %d\n", __builtin_parity(y), __builtin_ffs(x + 1));
    printf("%d %d\n", __builtin_clrsb(twice(x / 2)), __builtin_ffs(bump(&self)));
    printf("%d %d\n", __builtin_clzg(y, -1), __builtin_ctzg(y, x));
    printf("%d\n", __builtin_clzg(y, bump(&self)));
    printf("%d\n", self);
}

static int change(struct flags *flags) {
    flags->b = 7;
    return flags->b + 1;
}

static void bit_fields(struct flags *flags, int x) {
    struct flags local = *flags;
    local.a = local.a + 1;
    local.b = -local.b;
    local.c = local.a * 3 + local.c;
    local.d = change(&local);
    flags->a += 2;
    flags->c = flags->c + x;
    flags->d = flags->b == 2 && x > 1;
    shared.c = shared.c + shared.a;
    printf("%u %d %u %u\n", local.a, local.b, local.c, local.d);
    printf("%u %d %u %u\n", flags->a, flags->b, flags->c, flags->d);
    printf("%u\n", shared.c);
}

static int dispatch(int x, int y) {
    int total = 0;
    if (y)
        goto inside;
    switch (x) {
    case 0:
        x = 2;
        total += 1;
        break;
    case 1:
        x = 0;
    inside:
        total += 10;
    case 2:
        x++;
        total += 100;
        break;
    default:
        total += 1000;
    }
    return total + x;
}

int main(void) {
    call_arguments(5);
    overflow(40000, 5u, LLONG_MIN, ULLONG_MAX);
    overflow(INT_MAX, UINT_MAX, -3, 4);
    overflow(-1, 0u, LLONG_MAX, 1ull << 63);
    bit_builtins(0, 0);
    bit_builtins(-8, 12);
    bit_builtins(INT_MIN, UINT_MAX);
    bit_fields(&(struct flags){2, 2, 5, 1}, 4);
    for (int x = 0; x < 4; x++)
        printf("%d %d\n", dispatch(x, 0), dispatch(x, 1));
    printf("%d\n", calls);
    return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(4))]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct flags {
// CHECK-NEXT:     __slate_bits_0: __slate_bits::__SlateBits0U0,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: mod __slate_bits {
// CHECK-NEXT:     #[derive(Clone, Copy)]
// CHECK-NEXT:     pub struct __SlateBits0U0 {
// CHECK-NEXT:         pub bytes: [u8; 3],
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl __slate_bits::__SlateBits0U0 {
// CHECK-NEXT:     const fn __get_a(&self) -> u32 {
// CHECK-NEXT:         bitint::load_bits(&self.bytes, 0, 3) as u32
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __set_a(&mut self, value: u32) {
// CHECK-NEXT:         bitint::store_bits(&mut self.bytes, 0, 3, value as u128)
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __get_b(&self) -> i32 {
// CHECK-NEXT:         bitint::load_bits_signed(&self.bytes, 3, 5) as i32
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __set_b(&mut self, value: i32) {
// CHECK-NEXT:         bitint::store_bits(&mut self.bytes, 3, 5, value as u128)
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __get_c(&self) -> u32 {
// CHECK-NEXT:         bitint::load_bits(&self.bytes, 8, 9) as u32
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __set_c(&mut self, value: u32) {
// CHECK-NEXT:         bitint::store_bits(&mut self.bytes, 8, 9, value as u128)
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __get_d(&self) -> u32 {
// CHECK-NEXT:         bitint::load_bits(&self.bytes, 17, 4) as u32
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __set_d(&mut self, value: u32) {
// CHECK-NEXT:         bitint::store_bits(&mut self.bytes, 17, 4, value as u128)
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static mut shared: flags = {
// CHECK-NEXT:     let mut [[T_0:__t[0-9]+]]: flags = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     [[T_0]].__slate_bits_0.__set_a(1u32);
// CHECK-NEXT:     [[T_0]].__slate_bits_0.__set_b(2i32);
// CHECK-NEXT:     [[T_0]].__slate_bits_0.__set_c(3u32);
// CHECK-NEXT:     [[T_0]].__slate_bits_0.__set_d(4u32);
// CHECK-NEXT:     [[T_0]]
// CHECK-NEXT: };
// CHECK-EMPTY:
// CHECK-NEXT: static mut calls: i32 = unsafe { core::mem::zeroed() };
// CHECK-EMPTY:
// CHECK-NEXT: fn bump(value: &mut i32) -> i32 {
// CHECK-NEXT:     *value += 10;
// CHECK-NEXT:     *value
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn twice(value: i32) -> i32 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         calls += 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     value * 2
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn store(value: i32, out: &mut i32) {
// CHECK-NEXT:     *out = value + 1;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn store_first(out: &mut i32, value: i32) {
// CHECK-NEXT:     *out += value;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn store_float(out: &mut f32, value: f32) {
// CHECK-NEXT:     *out += value;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn store_between(first: i32, out: &mut i32, last: i32) {
// CHECK-NEXT:     *out = first * 100 + last;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn call_arguments(x: i32) {
// CHECK-NEXT:     let mut out: i32 = 0;
// CHECK-NEXT:     let mut scaled: f32 = 1.0f32;
// CHECK-NEXT:     store(twice(x) + x, &mut out);
// CHECK-NEXT:     println!("{}", out);
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_0]] = out + x;
// CHECK-NEXT:         store_first(&mut out, [[T_0]])
// CHECK-NEXT:     };
// CHECK-NEXT:     println!("{}", out);
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_1:__t[0-9]+]] = twice(x);
// CHECK-NEXT:         let [[T_2:__t[0-9]+]] = out + 1;
// CHECK-NEXT:         store_between([[T_1]], &mut out, [[T_2]])
// CHECK-NEXT:     };
// CHECK-NEXT:     println!("{}", out);
// CHECK-NEXT:     store_first(&mut out, core::mem::size_of::<flags>() as i32);
// CHECK-NEXT:     store_float(&mut scaled, 2.5f32);
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%d %.2f\n".as_ptr(), out, scaled as f64) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn overflow(mut a: i32, b: u32, c: i64, d: u64) {
// CHECK-NEXT:     let mut narrow: i16 = 0;
// CHECK-NEXT:     let mut byte: u8 = 0;
// CHECK-NEXT:     let mut word: u32 = 0;
// CHECK-NEXT:     let mut wide: i64 = 0;
// CHECK-NEXT:     let mut unsigned_wide: u64 = 0;
// CHECK-NEXT:     let mut status: i32 = ({
// CHECK-NEXT:         let [[T_0]]: i128 = (a as i128) + (b as i128);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             *core::ptr::addr_of_mut!(narrow) = [[T_0]] as i16;
// CHECK-NEXT:         }
// CHECK-NEXT:         (([[T_0]] as i16) as i128) != [[T_0]]
// CHECK-NEXT:     }) as i32;
// CHECK-NEXT:     println!("{} {}", status, narrow as i32);
// CHECK-NEXT:     status = ({
// CHECK-NEXT:         let [[T_1]]: i128 = (b as i128) - (a as i128);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             *core::ptr::addr_of_mut!(byte) = [[T_1]] as u8;
// CHECK-NEXT:         }
// CHECK-NEXT:         (([[T_1]] as u8) as i128) != [[T_1]]
// CHECK-NEXT:     }) as i32;
// CHECK-NEXT:     println!("{} {}", status, byte as i32);
// CHECK-NEXT:     status = ({
// CHECK-NEXT:         let [[T_2]]: i128 = (a as i128) * (c as i128);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             *core::ptr::addr_of_mut!(word) = [[T_2]] as u32;
// CHECK-NEXT:         }
// CHECK-NEXT:         (([[T_2]] as u32) as i128) != [[T_2]]
// CHECK-NEXT:     }) as i32;
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%d %u\n".as_ptr(), status, word) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     status = ({
// CHECK-NEXT:         let [[T_3:__t[0-9]+]]: i128 = (c as i128) * (d as i128);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             *core::ptr::addr_of_mut!(wide) = [[T_3]] as i64;
// CHECK-NEXT:         }
// CHECK-NEXT:         (([[T_3]] as i64) as i128) != [[T_3]]
// CHECK-NEXT:     }) as i32;
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%d %lld\n".as_ptr(), status, wide) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     status = ({
// CHECK-NEXT:         let [[T_4:__t[0-9]+]]: i128 = d as i128;
// CHECK-NEXT:         let [[T_5:__t[0-9]+]]: i128 = d as i128;
// CHECK-NEXT:         let [[T_6:__t[0-9]+]]: i128 = [[T_4]].wrapping_mul([[T_5]]);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             *core::ptr::addr_of_mut!(wide) = [[T_6]] as i64;
// CHECK-NEXT:         }
// CHECK-NEXT:         [[T_4]].checked_mul([[T_5]]).is_none() || (([[T_6]] as i64) as i128) != [[T_6]]
// CHECK-NEXT:     }) as i32;
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%d %lld\n".as_ptr(), status, wide) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     status = ({
// CHECK-NEXT:         let [[T_7:__t[0-9]+]]: i128 = (c as i128) * (c as i128);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             *core::ptr::addr_of_mut!(unsigned_wide) = [[T_7]] as u64;
// CHECK-NEXT:         }
// CHECK-NEXT:         (([[T_7]] as u64) as i128) != [[T_7]]
// CHECK-NEXT:     }) as i32;
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%d %llu\n".as_ptr(), status, unsigned_wide) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     status = ({
// CHECK-NEXT:         let [[T_8:__t[0-9]+]]: i128 = (d as i128) - (c as i128);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             *core::ptr::addr_of_mut!(wide) = [[T_8]] as i64;
// CHECK-NEXT:         }
// CHECK-NEXT:         (([[T_8]] as i64) as i128) != [[T_8]]
// CHECK-NEXT:     }) as i32;
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%d %lld\n".as_ptr(), status, wide) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     status = ({
// CHECK-NEXT:         let [[T_9:__t[0-9]+]]: i128 = (a as i128) + (b as i128);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             *core::ptr::addr_of_mut!(a) = [[T_9]] as i32;
// CHECK-NEXT:         }
// CHECK-NEXT:         (([[T_9]] as i32) as i128) != [[T_9]]
// CHECK-NEXT:     }) as i32;
// CHECK-NEXT:     println!("{} {}", status, a);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn bit_builtins(x: i32, y: u32) {
// CHECK-NEXT:     let mut self_: i32 = x;
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {}",
// CHECK-NEXT:         if x == 0 { 0i32 } else { (x.trailing_zeros() as i32) + 1 },
// CHECK-NEXT:         ((if x < 0 { (!x).leading_zeros() } else { x.leading_zeros() }) - 1) as i32
// CHECK-NEXT:     );
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {}",
// CHECK-NEXT:         (y.count_ones() & 1) as i32,
// CHECK-NEXT:         {
// CHECK-NEXT:             let [[T_0]] = x + 1;
// CHECK-NEXT:             if [[T_0]] == 0 { 0i32 } else { ([[T_0]].trailing_zeros() as i32) + 1 }
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {}",
// CHECK-NEXT:         {
// CHECK-NEXT:             let [[T_1]] = twice(x / 2);
// CHECK-NEXT:             ((if [[T_1]] < 0 { (![[T_1]]).leading_zeros() } else { [[T_1]].leading_zeros() }) - 1)
// CHECK-NEXT:                 as i32
// CHECK-NEXT:         },
// CHECK-NEXT:         {
// CHECK-NEXT:             let [[T_2]] = bump(&mut self_);
// CHECK-NEXT:             if [[T_2]] == 0 { 0i32 } else { ([[T_2]].trailing_zeros() as i32) + 1 }
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {}",
// CHECK-NEXT:         if y == 0 { -1i32 } else { y.leading_zeros() as i32 },
// CHECK-NEXT:         if y == 0 { x } else { y.trailing_zeros() as i32 }
// CHECK-NEXT:     );
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{}",
// CHECK-NEXT:         {
// CHECK-NEXT:             let [[T_3]] = y;
// CHECK-NEXT:             let [[T_4]] = bump(&mut self_);
// CHECK-NEXT:             if [[T_3]] == 0 { [[T_4]] } else { [[T_3]].leading_zeros() as i32 }
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     println!("{}", self_);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn change(flags: &mut flags) -> i32 {
// CHECK-NEXT:     (*flags).__slate_bits_0.__set_b(7i32);
// CHECK-NEXT:     (*flags).__slate_bits_0.__get_b() + 1
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn bit_fields(flags: *mut flags, x: i32) {
// CHECK-NEXT:     let mut local: flags = unsafe { *flags };
// CHECK-NEXT:     local.__slate_bits_0.__set_a(((local.__slate_bits_0.__get_a() as i32) + 1) as u32);
// CHECK-NEXT:     local.__slate_bits_0.__set_b(-local.__slate_bits_0.__get_b());
// CHECK-NEXT:     local.__slate_bits_0
// CHECK-NEXT:         .__set_c(
// CHECK-NEXT:             ((local.__slate_bits_0.__get_a() as i32) * 3
// CHECK-NEXT:                 + (local.__slate_bits_0.__get_c() as i32)) as u32,
// CHECK-NEXT:         );
// CHECK-NEXT:     let [[T_0]] = change(&mut local) as u32;
// CHECK-NEXT:     local.__slate_bits_0.__set_d([[T_0]]);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (*flags).__slate_bits_0
// CHECK-NEXT:             .__set_a((((*flags).__slate_bits_0.__get_a() as i32) + 2) as u32)
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (*flags).__slate_bits_0
// CHECK-NEXT:             .__set_c((((*flags).__slate_bits_0.__get_c() as i32) + x) as u32)
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (*flags).__slate_bits_0
// CHECK-NEXT:             .__set_d(((*flags).__slate_bits_0.__get_b() == 2 && x > 1) as u32)
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (*core::ptr::addr_of_mut!(shared.__slate_bits_0))
// CHECK-NEXT:             .__set_c(
// CHECK-NEXT:                 (((*core::ptr::addr_of!(shared.__slate_bits_0)).__get_c() as i32)
// CHECK-NEXT:                     + ((*core::ptr::addr_of!(shared.__slate_bits_0)).__get_a() as i32))
// CHECK-NEXT:                     as u32,
// CHECK-NEXT:             )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%u %d %u %u\n".as_ptr(),
// CHECK-NEXT:             local.__slate_bits_0.__get_a() as i32,
// CHECK-NEXT:             local.__slate_bits_0.__get_b(),
// CHECK-NEXT:             local.__slate_bits_0.__get_c() as i32,
// CHECK-NEXT:             local.__slate_bits_0.__get_d() as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%u %d %u %u\n".as_ptr(),
// CHECK-NEXT:             (*flags).__slate_bits_0.__get_a() as i32,
// CHECK-NEXT:             (*flags).__slate_bits_0.__get_b(),
// CHECK-NEXT:             (*flags).__slate_bits_0.__get_c() as i32,
// CHECK-NEXT:             (*flags).__slate_bits_0.__get_d() as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%u\n".as_ptr(),
// CHECK-NEXT:             (*core::ptr::addr_of!(shared.__slate_bits_0)).__get_c() as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn dispatch(mut x: i32, y: i32) -> i32 {
// CHECK-NEXT:     let mut total: i32 = 0;
// CHECK-NEXT:     '[[JOIN_0:__join_[0-9]+]]: {
// CHECK-NEXT:         '[[JOIN_1:__join_[0-9]+]]: {
// CHECK-NEXT:             if y == 0 {
// CHECK-NEXT:                 if x == 0 {
// CHECK-NEXT:                     x = 2;
// CHECK-NEXT:                     total += 1;
// CHECK-NEXT:                     break '[[JOIN_0]];
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     if x == 1 {
// CHECK-NEXT:                         x = 0;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         if x == 2 {
// CHECK-NEXT:                             break '[[JOIN_1]];
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             total += 1000;
// CHECK-NEXT:                             break '[[JOIN_0]];
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             total += 10;
// CHECK-NEXT:         }
// CHECK-NEXT:         x += 1;
// CHECK-NEXT:         total += 100;
// CHECK-NEXT:     }
// CHECK-NEXT:     total + x
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0:__slate_compound_[0-9]+]]: flags = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     call_arguments(5i32);
// CHECK-NEXT:     overflow(
// CHECK-NEXT:         40000i32,
// CHECK-NEXT:         5u32,
// CHECK-NEXT:         -9223372036854775807i64 - 1i64,
// CHECK-NEXT:         9223372036854775807u64.wrapping_mul(2u64).wrapping_add(1),
// CHECK-NEXT:     );
// CHECK-NEXT:     overflow(
// CHECK-NEXT:         slate_support::INT_MAX as i32,
// CHECK-NEXT:         2147483647u32.wrapping_mul(2u32).wrapping_add(1),
// CHECK-NEXT:         -3i64,
// CHECK-NEXT:         4u64,
// CHECK-NEXT:     );
// CHECK-NEXT:     overflow(-1i32, 0u32, 9223372036854775807i64, 1u64 << 63i32);
// CHECK-NEXT:     bit_builtins(0i32, 0u32);
// CHECK-NEXT:     bit_builtins(-8i32, 12u32);
// CHECK-NEXT:     bit_builtins(
// CHECK-NEXT:         slate_support::INT_MIN as i32,
// CHECK-NEXT:         2147483647u32.wrapping_mul(2u32).wrapping_add(1),
// CHECK-NEXT:     );
// CHECK-NEXT:     bit_fields(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::ptr::addr_of_mut!(*{
// CHECK-NEXT:                 [[SLATE_COMPOUND_0]] = {
// CHECK-NEXT:                     let mut [[T_0]]: flags = core::mem::zeroed();
// CHECK-NEXT:                     [[T_0]].__slate_bits_0.__set_a(2u32);
// CHECK-NEXT:                     [[T_0]].__slate_bits_0.__set_b(2i32);
// CHECK-NEXT:                     [[T_0]].__slate_bits_0.__set_c(5u32);
// CHECK-NEXT:                     [[T_0]].__slate_bits_0.__set_d(1u32);
// CHECK-NEXT:                     [[T_0]]
// CHECK-NEXT:                 };
// CHECK-NEXT:                 core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:             })
// CHECK-NEXT:         },
// CHECK-NEXT:         4i32,
// CHECK-NEXT:     );
// CHECK-NEXT:     for x in 0i32..4i32 {
// CHECK-NEXT:         println!("{} {}", dispatch(x, 0i32), dispatch(x, 1i32));
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("{}", unsafe { calls });
// CHECK-NEXT:     0
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: unsafe extern "C-unwind" fn main(
// CHECK-NEXT:     argc: i32,
// CHECK-NEXT:     argv: *mut *mut core::ffi::c_char,
// CHECK-NEXT:     envp: *mut *mut core::ffi::c_char,
// CHECK-NEXT: ) -> i32 {
// CHECK-NEXT:     unsafe { __slate_main() }
// CHECK-NEXT: }
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
