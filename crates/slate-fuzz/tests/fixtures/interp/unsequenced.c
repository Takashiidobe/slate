// INTERP-ONLY

static int digits(int a, int b) { return 10 * a + b; }
static int read_after(int a, int *p) { return 10 * a + *p; }
static int identity(int n) { return n; }

int two_updates(void) {
  int i = 1;
  return digits(i++, i++);
}

int comparison(void) {
  int i = 1;
  return i++ < i;
}

int arithmetic(void) {
  int i = 1;
  return i++ + i;
}

int assignment(void) {
  int i = 1;
  i = i++;
  return i;
}

int evaluated_branch(void) {
  int i = 1;
  return i && digits(i++, i++);
}

int skipped_branch(void) {
  int i = 1;
  return 0 && digits(i++, i++);
}

int separate_expressions(void) {
  int i = 1;
  int a = i++;
  return digits(a, i++);
}

int comma_then_assignment(void) {
  int i = 1;
  i = (i++, i);
  return i;
}

int call_then_assignment(void) {
  int i = 1;
  i = identity(i++);
  return i;
}

int address_only(void) {
  int i = 1;
  return read_after(i++, &i);
}

static int conditional_argument(int take) {
  int i = 1;
  return digits(take ? i++ : 1, i++);
}

int skipped_argument(void) { return conditional_argument(0); }

int distinct_members(void) {
  struct { int a, b; } v = {1, 2};
  return digits(v.a++, v.b++);
}

static int subscripts(int i, int j) {
  int a[] = {1, 2};
  return digits(a[i]++, a[j]++);
}

int distinct_computed_subscripts(void) { return subscripts(0, 1); }

int atomic_assignments(void) {
  _Atomic int x = 0;
  return (x = 13) + (x = 29);
}

// CHECK: @two_updates: ub unsequenced-access in expression at line 9
// CHECK-NEXT: @comparison: ub unsequenced-access in expression at line 14
// CHECK-NEXT: @arithmetic: ub unsequenced-access in expression at line 19
// CHECK-NEXT: @assignment: ub unsequenced-access in expression at line 24
// CHECK-NEXT: @evaluated_branch: ub unsequenced-access in expression at line 30
// CHECK-NEXT: @skipped_branch: return i32 0
// CHECK-NEXT: @separate_expressions: return i32 12
// CHECK-NEXT: @comma_then_assignment: return i32 2
// CHECK-NEXT: @call_then_assignment: return i32 1
// CHECK-NEXT: @address_only: return i32 12
// CHECK-NEXT: @skipped_argument: return i32 11
// CHECK-NEXT: @distinct_members: return i32 12
// CHECK-NEXT: @distinct_computed_subscripts: return i32 12
// CHECK-NEXT: @atomic_assignments: ub unsequenced-access in expression at line 82
