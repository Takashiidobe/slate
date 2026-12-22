// INTERP-ONLY
int forward_goto(void) {
  int x = 1;
  goto done;
  x = 99;
done:
  return x + 10;
}

int backward_goto_loop(void) {
  int i = 0;
  int sum = 0;
loop:
  sum += i;
  i++;
  if (i < 100)
    goto loop;
  return sum;
}

int exit_nested_loops(void) {
  int found = -1;
  for (int i = 0; i < 10; i++) {
    for (int j = 0; j < 10; j++) {
      if (i * 10 + j == 42) {
        found = i * 10 + j;
        goto out;
      }
    }
  }
out:
  return found;
}

int goto_frees_scope_ub(void) {
  int *p = 0;
  {
    int local = 5;
    p = &local;
    goto escaped;
  }
escaped:
  return *p;
}

int preserve_scope_locals(void) {
  int x = 0;
  {
    int a = 10;
  again:
    x += a;
    if (x < 33) {
      a += 1;
      goto again;
    }
  }
  return x;
}

static int cross_if(int dir) {
  int r = 0;
  if (dir == 0) {
    r += 1;
    goto in_else;
  in_then:
    r += 20;
  } else {
    r += 100;
    goto in_then;
  in_else:
    r += 200;
  }
  return r;
}

int cross_if_branches(void) {
  return cross_if(0) * 1000 + cross_if(1);
}

int goto_into_loops(void) {
  int y = 0;
  int k = 0;
  goto in_while;
  while (y > 0 && y < 10) {
  in_while:
    y += 5;
  }
  goto in_for;
  for (; k > 0 && k < 3; k++) {
  in_for:
    y += 7;
    if (y >= 24)
      break;
  }
  return y * 10 + k;
}

int goto_into_switch(void) {
  int r = 0;
  int x = 9;
  goto inside;
  switch (x) {
  case 1:
  inside:
    r = 5;
    break;
  case 2:
    r = 8;
    break;
  }
  return r;
}

static int label_in_switch(int x) {
  switch (x) {
  case 1:
    goto shared;
  shared:
  case 2:
    return 7;
  default:
    return 3;
  }
}

int switch_with_labels(void) {
  return label_in_switch(1) * 100 + label_in_switch(2) * 10 + label_in_switch(9);
}

int skipped_goto_decls(void) {
  goto target;
  int a = 99;
  int arr[2];
  static int s = 40;
target:
  a = 2;
  arr[0] = 3;
  arr[1] = 4;
  return s + a + arr[0] + arr[1];
}

int skipped_goto_init_ub(void) {
  goto target;
  int a = 5;
target:
  return a;
}

int stacked_labels(void) {
  goto l1;
l1:
l2:
  return 7;
}

static int dispatch_table(int op, int x) {
  static const void *const table[] = { &&add1, &&mul3, &&neg };
  goto *table[op];
add1:
  return x + 1;
mul3:
  return x * 3;
neg:
  return -x;
}

int computed_goto_table(void) {
  return dispatch_table(0, 5) * 10000 + dispatch_table(1, 7) * 100 + (dispatch_table(2, -9));
}

static int dispatch_offsets(int op, int x) {
  static const long offsets[] = { &&l0 - &&l0, &&l1 - &&l0, &&l2 - &&l0 };
  goto *(&&l0 + offsets[op]);
l0:
  return x + 2;
l1:
  return x * 4;
l2:
  return x - 3;
}

int computed_goto_offsets(void) {
  return dispatch_offsets(0, 3) * 10000 + dispatch_offsets(1, 5) * 100 + dispatch_offsets(2, 10);
}

int label_addr_compare_and_roundtrip(void) {
  int ok = (&&a == &&a) * 100 + (&&a != &&b) * 10 + (&&a != 0);
  unsigned long long addr = (unsigned long long)&&b;
  goto *(void *)addr;
a:
  return 0;
b:
  return ok;
}

int computed_goto_null_ub(void) {
  void *p = 0;
  goto *p;
  return 0;
}

int computed_goto_invalid_ub(void) {
  void *p = (void *)123;
  goto *p;
  return 0;
}

int deref_label_addr_ub(void) {
  return *(int *)&&l;
l:
  return 0;
}

int infinite_goto(void) {
again:
  goto again;
}

// CHECK: @forward_goto: return i32 11
// CHECK-NEXT: @backward_goto_loop: return i32 4950
// CHECK-NEXT: @exit_nested_loops: return i32 42
// CHECK-NEXT: @goto_frees_scope_ub: ub use-after-scope in deref<ptr<i32>> at line 43
// CHECK-NEXT: @preserve_scope_locals: return i32 33
// CHECK-NEXT: @cross_if_branches: return i32 201120
// CHECK-NEXT: @goto_into_loops: return i32 241
// CHECK-NEXT: @goto_into_switch: return i32 5
// CHECK-NEXT: @switch_with_labels: return i32 773
// CHECK-NEXT: @skipped_goto_decls: return i32 49
// CHECK-NEXT: @skipped_goto_init_ub: ub uninitialized-read in read<i32> at line 146
// CHECK-NEXT: @stacked_labels: return i32 7
// CHECK-NEXT: @computed_goto_table: return i32 62109
// CHECK-NEXT: @computed_goto_offsets: return i32 52007
// CHECK-NEXT: @label_addr_compare_and_roundtrip: return i32 111
// CHECK-NEXT: @computed_goto_null_ub: ub null-deref in computed-goto<ptr<void>> at line 198
// CHECK-NEXT: @computed_goto_invalid_ub: ub invalid-pointer in computed-goto<ptr<void>> at line 204
// CHECK-NEXT: @deref_label_addr_ub: ub invalid-pointer in deref<ptr<i32>> at line 209
// CHECK-NEXT: @infinite_goto: out of fuel
