#include <stdio.h>

static unsigned long long ones(int bits) {
  return bits == 64 ? ~0ull : (1ull << bits) - 1;
}

int main(void) {
  unsigned char cb = 7;
  unsigned char sb = __builtin_addcb(255, 0, 2, &cb);
  printf("addcb %u %u\n", sb, cb);
  sb = __builtin_addcb(200, 100, 0, &cb);
  printf("addcb %u %u\n", sb, cb);
  sb = __builtin_addcb(10, 20, 1, &cb);
  printf("addcb %u %u\n", sb, cb);
  sb = __builtin_subcb(0, 0, 3, &cb);
  printf("subcb %u %u\n", sb, cb);
  sb = __builtin_subcb(5, 3, 2, &cb);
  printf("subcb %u %u\n", sb, cb);
  sb = __builtin_subcb(255, 254, 200, &cb);
  printf("subcb %u %u\n", sb, cb);

  unsigned short cs = 9;
  unsigned short ss = __builtin_addcs(65535, 1, 65535, &cs);
  printf("addcs %u %u\n", ss, cs);
  ss = __builtin_subcs(1, 2, 65535, &cs);
  printf("subcs %u %u\n", ss, cs);

  unsigned int ci = 5;
  unsigned int si = __builtin_addc(4294967295u, 0u, 4u, &ci);
  printf("addc %u %u\n", si, ci);
  si = __builtin_subc(3u, 1u, 1u, &ci);
  printf("subc %u %u\n", si, ci);
  si = __builtin_subc(0u, 0u, 4294967295u, &ci);
  printf("subc %u %u\n", si, ci);

  unsigned long cl = 3;
  unsigned long lmax = (unsigned long)ones((int)sizeof(long) * 8);
  unsigned long sl = __builtin_addcl(lmax, lmax, 2, &cl);
  printf("addcl %llu %lu\n", (unsigned long long)(sl - lmax), cl);
  sl = __builtin_subcl(0, lmax, lmax, &cl);
  printf("subcl %llu %lu\n", (unsigned long long)(sl - 2), cl);

  unsigned long long cll = 2;
  unsigned long long a[2] = {~0ull, 1}, b[2] = {1, 2}, r[2];
  r[0] = __builtin_addcll(a[0], b[0], 0, &cll);
  r[1] = __builtin_addcll(a[1], b[1], cll, &cll);
  printf("addcll %llu %llu %llu\n", r[0], r[1], cll);
  r[0] = __builtin_subcll(0, 1, 0, &cll);
  r[1] = __builtin_subcll(5, 2, cll, &cll);
  printf("subcll %llu %llu %llu\n", r[0], r[1], cll);
  r[0] = __builtin_subcll(5, 2, ~0ull, &cll);
  printf("subcll %llu %llu\n", r[0], cll);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlign16<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: fn ones(bits: i32) -> u64 {
// CHECK-NEXT:     if bits == 64 { !0 } else { (1u64 << bits).wrapping_sub(1) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut cb: u8 = 7;
// CHECK-NEXT:     let mut sb: u8 = {
// CHECK-NEXT:         let [[T_0:__t[0-9]+]] = 255u8;
// CHECK-NEXT:         let [[T_1:__t[0-9]+]] = 0u8;
// CHECK-NEXT:         let [[T_2:__t[0-9]+]] = 2u8;
// CHECK-NEXT:         let [[T_3:__t[0-9]+]] = core::ptr::addr_of_mut!(cb);
// CHECK-NEXT:         let [[T_4:__t[0-9]+]] = [[T_0]].wrapping_add([[T_1]]);
// CHECK-NEXT:         let [[T_5:__t[0-9]+]] = [[T_4]].wrapping_add([[T_2]]);
// CHECK-NEXT:         unsafe { [[T_3]].write((([[T_4]] < [[T_0]]) | ([[T_5]] < [[T_4]])) as u8) };
// CHECK-NEXT:         [[T_5]]
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"addcb %u %u\n".as_ptr(), sb as i32, cb as i32) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     sb = {
// CHECK-NEXT:         let [[T_6:__t[0-9]+]] = 200u8;
// CHECK-NEXT:         let [[T_7:__t[0-9]+]] = 100u8;
// CHECK-NEXT:         let [[T_8:__t[0-9]+]] = 0u8;
// CHECK-NEXT:         let [[T_9:__t[0-9]+]] = core::ptr::addr_of_mut!(cb);
// CHECK-NEXT:         let [[T_10:__t[0-9]+]] = [[T_6]].wrapping_add([[T_7]]);
// CHECK-NEXT:         let [[T_11:__t[0-9]+]] = [[T_10]].wrapping_add([[T_8]]);
// CHECK-NEXT:         unsafe { [[T_9]].write((([[T_10]] < [[T_6]]) | ([[T_11]] < [[T_10]])) as u8) };
// CHECK-NEXT:         [[T_11]]
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"addcb %u %u\n".as_ptr(), sb as i32, cb as i32) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     sb = {
// CHECK-NEXT:         let [[T_12:__t[0-9]+]] = 10u8;
// CHECK-NEXT:         let [[T_13:__t[0-9]+]] = 20u8;
// CHECK-NEXT:         let [[T_14:__t[0-9]+]] = 1u8;
// CHECK-NEXT:         let [[T_15:__t[0-9]+]] = core::ptr::addr_of_mut!(cb);
// CHECK-NEXT:         let [[T_16:__t[0-9]+]] = [[T_12]].wrapping_add([[T_13]]);
// CHECK-NEXT:         let [[T_17:__t[0-9]+]] = [[T_16]].wrapping_add([[T_14]]);
// CHECK-NEXT:         unsafe { [[T_15]].write((([[T_16]] < [[T_12]]) | ([[T_17]] < [[T_16]])) as u8) };
// CHECK-NEXT:         [[T_17]]
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"addcb %u %u\n".as_ptr(), sb as i32, cb as i32) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     sb = {
// CHECK-NEXT:         let [[T_18:__t[0-9]+]] = 0u8;
// CHECK-NEXT:         let [[T_19:__t[0-9]+]] = 0u8;
// CHECK-NEXT:         let [[T_20:__t[0-9]+]] = 3u8;
// CHECK-NEXT:         let [[T_21:__t[0-9]+]] = core::ptr::addr_of_mut!(cb);
// CHECK-NEXT:         let [[T_22:__t[0-9]+]] = [[T_18]].wrapping_sub([[T_19]]);
// CHECK-NEXT:         let [[T_23:__t[0-9]+]] = [[T_22]].wrapping_sub([[T_20]]);
// CHECK-NEXT:         unsafe { [[T_21]].write((([[T_18]] < [[T_19]]) | ([[T_22]] < [[T_20]])) as u8) };
// CHECK-NEXT:         [[T_23]]
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"subcb %u %u\n".as_ptr(), sb as i32, cb as i32) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     sb = {
// CHECK-NEXT:         let [[T_24:__t[0-9]+]] = 5u8;
// CHECK-NEXT:         let [[T_25:__t[0-9]+]] = 3u8;
// CHECK-NEXT:         let [[T_26:__t[0-9]+]] = 2u8;
// CHECK-NEXT:         let [[T_27:__t[0-9]+]] = core::ptr::addr_of_mut!(cb);
// CHECK-NEXT:         let [[T_28:__t[0-9]+]] = [[T_24]].wrapping_sub([[T_25]]);
// CHECK-NEXT:         let [[T_29:__t[0-9]+]] = [[T_28]].wrapping_sub([[T_26]]);
// CHECK-NEXT:         unsafe { [[T_27]].write((([[T_24]] < [[T_25]]) | ([[T_28]] < [[T_26]])) as u8) };
// CHECK-NEXT:         [[T_29]]
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"subcb %u %u\n".as_ptr(), sb as i32, cb as i32) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     sb = {
// CHECK-NEXT:         let [[T_30:__t[0-9]+]] = 255u8;
// CHECK-NEXT:         let [[T_31:__t[0-9]+]] = 254u8;
// CHECK-NEXT:         let [[T_32:__t[0-9]+]] = 200u8;
// CHECK-NEXT:         let [[T_33:__t[0-9]+]] = core::ptr::addr_of_mut!(cb);
// CHECK-NEXT:         let [[T_34:__t[0-9]+]] = [[T_30]].wrapping_sub([[T_31]]);
// CHECK-NEXT:         let [[T_35:__t[0-9]+]] = [[T_34]].wrapping_sub([[T_32]]);
// CHECK-NEXT:         unsafe { [[T_33]].write((([[T_30]] < [[T_31]]) | ([[T_34]] < [[T_32]])) as u8) };
// CHECK-NEXT:         [[T_35]]
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"subcb %u %u\n".as_ptr(), sb as i32, cb as i32) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let mut cs: u16 = 9;
// CHECK-NEXT:     let mut ss: u16 = {
// CHECK-NEXT:         let [[T_36:__t[0-9]+]] = 65535u16;
// CHECK-NEXT:         let [[T_37:__t[0-9]+]] = 1u16;
// CHECK-NEXT:         let [[T_38:__t[0-9]+]] = 65535u16;
// CHECK-NEXT:         let [[T_39:__t[0-9]+]] = core::ptr::addr_of_mut!(cs);
// CHECK-NEXT:         let [[T_40:__t[0-9]+]] = [[T_36]].wrapping_add([[T_37]]);
// CHECK-NEXT:         let [[T_41:__t[0-9]+]] = [[T_40]].wrapping_add([[T_38]]);
// CHECK-NEXT:         unsafe { [[T_39]].write((([[T_40]] < [[T_36]]) | ([[T_41]] < [[T_40]])) as u16) };
// CHECK-NEXT:         [[T_41]]
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"addcs %u %u\n".as_ptr(), ss as i32, cs as i32) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     ss = {
// CHECK-NEXT:         let [[T_42:__t[0-9]+]] = 1u16;
// CHECK-NEXT:         let [[T_43:__t[0-9]+]] = 2u16;
// CHECK-NEXT:         let [[T_44:__t[0-9]+]] = 65535u16;
// CHECK-NEXT:         let [[T_45:__t[0-9]+]] = core::ptr::addr_of_mut!(cs);
// CHECK-NEXT:         let [[T_46:__t[0-9]+]] = [[T_42]].wrapping_sub([[T_43]]);
// CHECK-NEXT:         let [[T_47:__t[0-9]+]] = [[T_46]].wrapping_sub([[T_44]]);
// CHECK-NEXT:         unsafe { [[T_45]].write((([[T_42]] < [[T_43]]) | ([[T_46]] < [[T_44]])) as u16) };
// CHECK-NEXT:         [[T_47]]
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"subcs %u %u\n".as_ptr(), ss as i32, cs as i32) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let mut ci: u32 = 5;
// CHECK-NEXT:     let mut si: u32 = {
// CHECK-NEXT:         let [[T_48:__t[0-9]+]] = 4294967295u32;
// CHECK-NEXT:         let [[T_49:__t[0-9]+]] = 0u32;
// CHECK-NEXT:         let [[T_50:__t[0-9]+]] = 4u32;
// CHECK-NEXT:         let [[T_51:__t[0-9]+]] = core::ptr::addr_of_mut!(ci);
// CHECK-NEXT:         let [[T_52:__t[0-9]+]] = [[T_48]].wrapping_add([[T_49]]);
// CHECK-NEXT:         let [[T_53:__t[0-9]+]] = [[T_52]].wrapping_add([[T_50]]);
// CHECK-NEXT:         unsafe { [[T_51]].write((([[T_52]] < [[T_48]]) | ([[T_53]] < [[T_52]])) as u32) };
// CHECK-NEXT:         [[T_53]]
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"addc %u %u\n".as_ptr(), si, ci) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     si = {
// CHECK-NEXT:         let [[T_54:__t[0-9]+]] = 3u32;
// CHECK-NEXT:         let [[T_55:__t[0-9]+]] = 1u32;
// CHECK-NEXT:         let [[T_56:__t[0-9]+]] = 1u32;
// CHECK-NEXT:         let [[T_57:__t[0-9]+]] = core::ptr::addr_of_mut!(ci);
// CHECK-NEXT:         let [[T_58:__t[0-9]+]] = [[T_54]].wrapping_sub([[T_55]]);
// CHECK-NEXT:         let [[T_59:__t[0-9]+]] = [[T_58]].wrapping_sub([[T_56]]);
// CHECK-NEXT:         unsafe { [[T_57]].write((([[T_54]] < [[T_55]]) | ([[T_58]] < [[T_56]])) as u32) };
// CHECK-NEXT:         [[T_59]]
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"subc %u %u\n".as_ptr(), si, ci) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     si = {
// CHECK-NEXT:         let [[T_60:__t[0-9]+]] = 0u32;
// CHECK-NEXT:         let [[T_61:__t[0-9]+]] = 0u32;
// CHECK-NEXT:         let [[T_62:__t[0-9]+]] = 4294967295u32;
// CHECK-NEXT:         let [[T_63:__t[0-9]+]] = core::ptr::addr_of_mut!(ci);
// CHECK-NEXT:         let [[T_64:__t[0-9]+]] = [[T_60]].wrapping_sub([[T_61]]);
// CHECK-NEXT:         let [[T_65:__t[0-9]+]] = [[T_64]].wrapping_sub([[T_62]]);
// CHECK-NEXT:         unsafe { [[T_63]].write((([[T_60]] < [[T_61]]) | ([[T_64]] < [[T_62]])) as u32) };
// CHECK-NEXT:         [[T_65]]
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"subc %u %u\n".as_ptr(), si, ci) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let mut cl: u64 = 3;
// CHECK-NEXT:     let lmax: u64 = ones((core::mem::size_of::<i64>() as i32) * 8) as u64;
// CHECK-NEXT:     let mut sl: u64 = {
// CHECK-NEXT:         let [[T_66:__t[0-9]+]] = 2u64;
// CHECK-NEXT:         let [[T_67:__t[0-9]+]] = core::ptr::addr_of_mut!(cl);
// CHECK-NEXT:         let [[T_68:__t[0-9]+]] = lmax.wrapping_add(lmax);
// CHECK-NEXT:         let [[T_69:__t[0-9]+]] = [[T_68]].wrapping_add([[T_66]]);
// CHECK-NEXT:         unsafe { [[T_67]].write((([[T_68]] < lmax) | ([[T_69]] < [[T_68]])) as u64) };
// CHECK-NEXT:         [[T_69]]
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"addcl %llu %lu\n".as_ptr(),
// CHECK-NEXT:             sl.wrapping_sub(lmax) as u64,
// CHECK-NEXT:             cl,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     sl = {
// CHECK-NEXT:         let [[T_70:__t[0-9]+]] = 0u64;
// CHECK-NEXT:         let [[T_71:__t[0-9]+]] = core::ptr::addr_of_mut!(cl);
// CHECK-NEXT:         let [[T_72:__t[0-9]+]] = [[T_70]].wrapping_sub(lmax);
// CHECK-NEXT:         let [[T_73:__t[0-9]+]] = [[T_72]].wrapping_sub(lmax);
// CHECK-NEXT:         unsafe { [[T_71]].write((([[T_70]] < lmax) | ([[T_72]] < lmax)) as u64) };
// CHECK-NEXT:         [[T_73]]
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"subcl %llu %lu\n".as_ptr(),
// CHECK-NEXT:             sl.wrapping_sub(2) as u64,
// CHECK-NEXT:             cl,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let mut cll: u64 = 2;
// CHECK-NEXT:     let a: __SlateAlign16<[u64; 2]> = __SlateAlign16([!0u64, 1u64]);
// CHECK-NEXT:     let b: __SlateAlign16<[u64; 2]> = __SlateAlign16([1u64, 2u64]);
// CHECK-NEXT:     let mut r: __SlateAlign16<[u64; 2]> = __SlateAlign16([0u64; 2]);
// CHECK-NEXT:     r.0[0] = {
// CHECK-NEXT:         let [[T_74:__t[0-9]+]] = a.0[0];
// CHECK-NEXT:         let [[T_75:__t[0-9]+]] = b.0[0];
// CHECK-NEXT:         let [[T_76:__t[0-9]+]] = 0u64;
// CHECK-NEXT:         let [[T_77:__t[0-9]+]] = core::ptr::addr_of_mut!(cll);
// CHECK-NEXT:         let [[T_78:__t[0-9]+]] = [[T_74]].wrapping_add([[T_75]]);
// CHECK-NEXT:         let [[T_79:__t[0-9]+]] = [[T_78]].wrapping_add([[T_76]]);
// CHECK-NEXT:         unsafe { [[T_77]].write((([[T_78]] < [[T_74]]) | ([[T_79]] < [[T_78]])) as u64) };
// CHECK-NEXT:         [[T_79]]
// CHECK-NEXT:     };
// CHECK-NEXT:     r.0[1] = {
// CHECK-NEXT:         let [[T_80:__t[0-9]+]] = a.0[1];
// CHECK-NEXT:         let [[T_81:__t[0-9]+]] = b.0[1];
// CHECK-NEXT:         let [[T_82:__t[0-9]+]] = core::ptr::addr_of_mut!(cll);
// CHECK-NEXT:         let [[T_83:__t[0-9]+]] = [[T_80]].wrapping_add([[T_81]]);
// CHECK-NEXT:         let [[T_84:__t[0-9]+]] = [[T_83]].wrapping_add(cll);
// CHECK-NEXT:         unsafe { [[T_82]].write((([[T_83]] < [[T_80]]) | ([[T_84]] < [[T_83]])) as u64) };
// CHECK-NEXT:         [[T_84]]
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"addcll %llu %llu %llu\n".as_ptr(), r.0[0], r.0[1], cll)
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     r.0[0] = {
// CHECK-NEXT:         let [[T_85:__t[0-9]+]] = 0u64;
// CHECK-NEXT:         let [[T_86:__t[0-9]+]] = 1u64;
// CHECK-NEXT:         let [[T_87:__t[0-9]+]] = 0u64;
// CHECK-NEXT:         let [[T_88:__t[0-9]+]] = core::ptr::addr_of_mut!(cll);
// CHECK-NEXT:         let [[T_89:__t[0-9]+]] = [[T_85]].wrapping_sub([[T_86]]);
// CHECK-NEXT:         let [[T_90:__t[0-9]+]] = [[T_89]].wrapping_sub([[T_87]]);
// CHECK-NEXT:         unsafe { [[T_88]].write((([[T_85]] < [[T_86]]) | ([[T_89]] < [[T_87]])) as u64) };
// CHECK-NEXT:         [[T_90]]
// CHECK-NEXT:     };
// CHECK-NEXT:     r.0[1] = {
// CHECK-NEXT:         let [[T_91:__t[0-9]+]] = 5u64;
// CHECK-NEXT:         let [[T_92:__t[0-9]+]] = 2u64;
// CHECK-NEXT:         let [[T_93:__t[0-9]+]] = core::ptr::addr_of_mut!(cll);
// CHECK-NEXT:         let [[T_94:__t[0-9]+]] = [[T_91]].wrapping_sub([[T_92]]);
// CHECK-NEXT:         let [[T_95:__t[0-9]+]] = [[T_94]].wrapping_sub(cll);
// CHECK-NEXT:         unsafe { [[T_93]].write((([[T_91]] < [[T_92]]) | ([[T_94]] < cll)) as u64) };
// CHECK-NEXT:         [[T_95]]
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"subcll %llu %llu %llu\n".as_ptr(), r.0[0], r.0[1], cll)
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     r.0[0] = {
// CHECK-NEXT:         let [[T_96:__t[0-9]+]] = 5u64;
// CHECK-NEXT:         let [[T_97:__t[0-9]+]] = 2u64;
// CHECK-NEXT:         let [[T_98:__t[0-9]+]] = !0u64;
// CHECK-NEXT:         let [[T_99:__t[0-9]+]] = core::ptr::addr_of_mut!(cll);
// CHECK-NEXT:         let [[T_100:__t[0-9]+]] = [[T_96]].wrapping_sub([[T_97]]);
// CHECK-NEXT:         let [[T_101:__t[0-9]+]] = [[T_100]].wrapping_sub([[T_98]]);
// CHECK-NEXT:         unsafe { [[T_99]].write((([[T_96]] < [[T_97]]) | ([[T_100]] < [[T_98]])) as u64) };
// CHECK-NEXT:         [[T_101]]
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"subcll %llu %llu\n".as_ptr(), r.0[0], cll) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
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
