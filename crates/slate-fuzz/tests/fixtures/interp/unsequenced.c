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

int taken_argument(void) { return conditional_argument(1); }

int overlapping_computed_subscripts(void) { return subscripts(0, 0); }

static int pointer_arguments(int *p, int *q) {
  return digits((*p)++, (*q)++);
}

int aliasing_pointers(void) {
  int i = 1;
  return pointer_arguments(&i, &i);
}

int disjoint_pointers(void) {
  int i = 1, j = 2;
  return pointer_arguments(&i, &j);
}

static int pointer_read(int *p, int *q) {
  return (*p)++ + *q;
}

int aliasing_read(void) {
  int i = 1;
  return pointer_read(&i, &i);
}

int disjoint_read(void) {
  int i = 1, j = 2;
  return pointer_read(&i, &j);
}

static int counter;

static int increment_counter(int *p) { return (*p)++; }

int sequenced_call_body(void) {
  counter = 1;
  return digits(increment_counter(&counter), counter++);
}

int repeated_group(void) {
  int i = 1, j = 2;
  int n = 0;
  for (int k = 0; k < 2; ++k)
    n += digits(k ? i++ : j++, k ? j++ : i++);
  return n;
}

static int discarded_read(int *p, int *q) {
  (void)((*p)++ + *q);
  return *p;
}

int aliasing_discarded_read(void) {
  int i = 1;
  return discarded_read(&i, &i);
}

int disjoint_discarded_read(void) {
  int i = 1, j = 2;
  return discarded_read(&i, &j);
}

struct bitfields { unsigned a : 4, b : 4; };

static int bitfield_arguments(struct bitfields *p, struct bitfields *q) {
  return digits(p->a++, q->b++);
}

int disjoint_bitfields(void) {
  struct bitfields v = {1, 2};
  return bitfield_arguments(&v, &v);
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
// CHECK-NEXT: @taken_argument: ub unsequenced-access in expression at line 63
// CHECK-NEXT: @overlapping_computed_subscripts: ub unsequenced-access in expression at line 75
// CHECK-NEXT: @aliasing_pointers: ub unsequenced-access in expression at line 90
// CHECK-NEXT: @disjoint_pointers: return i32 12
// CHECK-NEXT: @aliasing_read: ub unsequenced-access in expression at line 104
// CHECK-NEXT: @disjoint_read: return i32 3
// CHECK-NEXT: @sequenced_call_body: return i32 12
// CHECK-NEXT: @repeated_group: return i32 44
// CHECK-NEXT: @aliasing_discarded_read: ub unsequenced-access in expression at line 135
// CHECK-NEXT: @disjoint_discarded_read: return i32 2
// CHECK-NEXT: @disjoint_bitfields: return i32 12
