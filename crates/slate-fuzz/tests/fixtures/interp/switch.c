// INTERP-ONLY
static int pick(int x) {
  switch (x) {
  case 1:
    return 10;
  case 2:
    return 20;
  default:
    return 99;
  }
}

int basic_switch(void) {
  return pick(1) * 10000 + pick(2) * 100 + pick(5);
}

int no_match_no_default(void) {
  int x = 3;
  int r = 7;
  switch (x++) {
  case 1:
    r = 1;
    break;
  case 2:
    r = 2;
    break;
  }
  return r * 10 + x;
}

int empty_switch_side_effect(void) {
  int x = 4;
  switch (x++) {
  }
  return x;
}

static int fall(int x) {
  int r = 0;
  switch (x) {
  case 1:
  case 2:
    r += 1;
  case 3:
    r += 10;
    break;
  case 4:
    r += 100;
  }
  return r;
}

int fallthrough(void) {
  return fall(1) * 100000 + fall(2) * 10000 + fall(3) * 1000 + fall(4) + fall(5);
}

static int default_first(int x) {
  int r = 0;
  switch (x) {
  default:
    r += 10;
  case 1:
    r += 1;
    break;
  case 2:
    r += 2;
  }
  return r;
}

int default_before_cases(void) {
  return default_first(0) * 100 + default_first(1) * 10 + default_first(2);
}

static int ranged(int x) {
  switch (x) {
  case -5 ... -1:
    return 1;
  case 0:
    return 2;
  case 1 ... 10:
    return 3;
  default:
    return 4;
  }
}

int case_ranges(void) {
  return ranged(-5) * 10000 + ranged(-1) * 1000 + ranged(0) * 100 + ranged(10) * 10 + ranged(11);
}

int wide_discriminant(void) {
  unsigned long long x = 0xffffffff00000005ULL;
  switch (x) {
  case 5:
    return 1;
  case 0xffffffff00000005ULL:
    return 42;
  default:
    return 0;
  }
}

int nested_switch(void) {
  int sum = 0;
  for (int a = 0; a < 3; a++) {
    switch (a) {
    case 0:
      sum += 1;
      break;
    case 1:
      for (int b = 0; b < 3; b++) {
        switch (b) {
        case 1:
          sum += 10;
          break;
        default:
          sum += 100;
          break;
        }
      }
      sum += 1000;
      break;
    case 2:
      continue;
    }
    sum += 10000;
  }
  return sum;
}

static int nested_if(int x, int flag) {
  int y = 0;
  switch (x) {
  case 1:
    y = 10;
    if (flag) {
      y += 1;
    case 2:
      y += 2;
    } else {
      y += 100;
    case 3:
      y += 3;
    }
    break;
  }
  return y;
}

int nested_in_if(void) {
  return nested_if(1, 1) * 10000 + nested_if(1, 0) * 100 + nested_if(2, 0) * 10 + nested_if(3, 1);
}

static int nested_loops(int x) {
  int y = 0;
  int k = 0;
  switch (x) {
  case 1:
    while (y > 0 && y < 10) {
    case 2:
      y += 5;
      if (y >= 12)
        break;
    }
    break;
  case 3:
    for (; k > 0 && k < 3; k++) {
    case 4:
      y += 7;
      if (y >= 14)
        break;
    }
    break;
  }
  return y * 10 + k;
}

int nested_in_loops(void) {
  return nested_loops(1) * 1000000 + nested_loops(2) * 1000 + nested_loops(3) * 100000 + nested_loops(4);
}

static int nested_labels(int x) {
  switch (x) {
  default:
  case 1:
    return 11;
  case 2:
    return 22;
  }
}

int nested_default_case(void) {
  return nested_labels(0) * 10000 + nested_labels(1) * 100 + nested_labels(2);
}

int skipped_declarations(void) {
  int x = 1;
  switch (x) {
    int a = 99;
    int arr[2];
    static int s = 40;
  case 1:
    a = 2;
    arr[0] = 3;
    arr[1] = 4;
    return s + a + arr[0] + arr[1];
  }
  return 0;
}

int skipped_init_ub(void) {
  int x = 1;
  switch (x) {
    int a = 5;
  case 1:
    return a;
  }
  return 0;
}

int duffs_device(void) {
  int src[11];
  int dst[11];
  for (int i = 0; i < 11; i++) {
    src[i] = i + 1;
    dst[i] = 0;
  }
  int *to = dst;
  int *from = src;
  int count = 11;
  int n = (count + 7) / 8;
  switch (count % 8) {
  case 0: do { *to++ = *from++;
  case 7:      *to++ = *from++;
  case 6:      *to++ = *from++;
  case 5:      *to++ = *from++;
  case 4:      *to++ = *from++;
  case 3:      *to++ = *from++;
  case 2:      *to++ = *from++;
  case 1:      *to++ = *from++;
          } while (--n > 0);
  }
  int sum = 0;
  for (int i = 0; i < 11; i++)
    sum += dst[i];
  return sum;
}

// CHECK: @basic_switch: return i32 102099
// CHECK-NEXT: @no_match_no_default: return i32 74
// CHECK-NEXT: @empty_switch_side_effect: return i32 5
// CHECK-NEXT: @fallthrough: return i32 1220100
// CHECK-NEXT: @default_before_cases: return i32 1112
// CHECK-NEXT: @case_ranges: return i32 11234
// CHECK-NEXT: @wide_discriminant: return i32 42
// CHECK-NEXT: @nested_switch: return i32 21211
// CHECK-NEXT: @nested_in_if: return i32 141323
// CHECK-NEXT: @nested_in_loops: return i32 100141
// CHECK-NEXT: @nested_default_case: return i32 111122
// CHECK-NEXT: @skipped_declarations: return i32 49
// CHECK-NEXT: @skipped_init_ub: ub uninitialized-read in read<i32> at line 217
// CHECK-NEXT: @duffs_device: return i32 66
