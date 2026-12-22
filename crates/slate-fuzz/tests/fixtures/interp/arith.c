int add_sub_mul(void) {
  int a = 46341, b = -7;
  return a * 3 - b + (b * b);
}

unsigned unsigned_wrap(void) {
  unsigned u = 0;
  u -= 1;
  return u * 2u + 5u;
}

int div_rem_signs(void) {
  int a = -17, b = 4;
  return (a / b) * 1000 + (a % b) * 100 + (17 / -4) * 10 + (17 % -4);
}

int shifts(void) {
  int a = -17;
  unsigned u = 0x80000000u;
  return (a >> 2) + (int)(u >> 31) + (3 << 4);
}

int bitwise(void) {
  unsigned char c = 0xF0;
  return (c ^ 0xFF) | (~0 & 0x100) | (c & 0x30);
}

int compare_logical(void) {
  int x = 5, hit = 0;
  int a = (x > 2 && x < 10) + (x == 5 || (hit = 1)) * 10;
  int b = (x != 5 && (hit = 2)) * 100;
  return a + b + hit * 1000;
}

int conditional_comma(void) {
  int x = 3, y = 0, z = 0;
  y = x > 2 ? (z = 4, 7) : (z = 9);
  return y * 100 + z * 10 + x;
}

int increments(void) {
  int i = 5;
  int a = i++;
  int b = ++i;
  int c = i--;
  i <<= 2;
  i |= 1;
  return a * 1000 + b * 100 + c * 10 + i;
}

// CHECK: @add_sub_mul: return i32 139079
// CHECK-NEXT: @unsigned_wrap: return u32 3
// CHECK-NEXT: @div_rem_signs: return i32 -4139
// CHECK-NEXT: @shifts: return i32 44
// CHECK-NEXT: @bitwise: return i32 319
// CHECK-NEXT: @compare_logical: return i32 11
// CHECK-NEXT: @conditional_comma: return i32 743
// CHECK-NEXT: @increments: return i32 5795
