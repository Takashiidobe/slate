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

static void assign(int *p, int *q) { *p = (*q)++; }

int aliasing_assignment(void) {
  int i = 1;
  assign(&i, &i);
  return i;
}

int disjoint_assignment(void) {
  int i = 1, j = 2;
  assign(&i, &j);
  return digits(i, j);
}

static void assign_after_comma(int *p, int *q) { *p = ((*q)++, *q); }

int aliasing_comma_assignment(void) {
  int i = 1;
  assign_after_comma(&i, &i);
  return i;
}

static void assign_call(int *p, int *q) { *p = identity((*q)++); }

int aliasing_call_assignment(void) {
  int i = 1;
  assign_call(&i, &i);
  return i;
}

static void assign_condition(int *p, int *q) { *p = (*q)++ ? 5 : 6; }

int aliasing_condition_assignment(void) {
  int i = 1;
  assign_condition(&i, &i);
  return i;
}

static void assign_branch(int take, int *p, int *q) { *p = take ? (*q)++ : 9; }

int taken_branch_assignment(void) {
  int i = 1;
  assign_branch(1, &i, &i);
  return i;
}

int skipped_branch_assignment(void) {
  int i = 1;
  assign_branch(0, &i, &i);
  return i;
}

static void assign_statement_expression(int *p, int *q) {
  *p = ({ int old = (*q)++; old + 4; });
}

int aliasing_statement_expression(void) {
  int i = 1;
  assign_statement_expression(&i, &i);
  return i;
}

static void subscript_update(int *a, int *p, int *q) { a[(*p)++] = *q; }

int aliasing_subscript_update(void) {
  int a[4] = {0}, i = 1;
  subscript_update(a, &i, &i);
  return a[1];
}

int disjoint_subscript_update(void) {
  int a[4] = {0}, i = 1, j = 7;
  subscript_update(a, &i, &j);
  return digits(a[1], i);
}

static void subscript_read(int *a, int *p, int *q) {
  a[*p] = identity((*q)++);
}

int aliasing_subscript_read(void) {
  int a[4] = {0}, i = 1;
  subscript_read(a, &i, &i);
  return a[1];
}

int disjoint_subscript_read(void) {
  int a[4] = {0}, i = 1, j = 7;
  subscript_read(a, &i, &j);
  return digits(a[1], j);
}

static void compound(int *p, int *q) { *p += (*q)++; }

int aliasing_compound(void) {
  int i = 1;
  compound(&i, &i);
  return i;
}

int disjoint_compound(void) {
  int i = 1, j = 2;
  compound(&i, &j);
  return digits(i, j);
}

int compound_reads_before_comma(void) {
  int i = 1;
  i += (i++, 1);
  return i;
}

static void compound_subscript(int *a, int *p, int *q) { a[(*p)++] += *q; }

int aliasing_compound_subscript(void) {
  int a[4] = {0}, i = 1;
  compound_subscript(a, &i, &i);
  return a[1];
}

int disjoint_compound_subscript(void) {
  int a[4] = {0}, i = 1, j = 7;
  compound_subscript(a, &i, &j);
  return digits(a[1], i);
}

static int chained(int *p, int *q) { return *p = *q = 3; }

int aliasing_chain(void) {
  int i;
  return chained(&i, &i);
}

int disjoint_chain(void) {
  int i, j;
  return chained(&i, &j);
}

int store_through_updated_pointer(void) {
  int a[2] = {0}, *p = a;
  int **q = &p;
  *(*q)++ = 4;
  return digits(a[0], p - a);
}

static void assign_bitfield(struct bitfields *p, struct bitfields *q) {
  p->a = q->b++;
}

int disjoint_bitfield_assignment(void) {
  struct bitfields v = {1, 2};
  assign_bitfield(&v, &v);
  return digits(v.a, v.b);
}

int repeated_assignment(void) {
  int a[3] = {0}, n = 0;
  for (int i = 0; i < 3; ++i)
    assign(&a[i], &n);
  return digits(a[2], n);
}

int builtin_call_result(void) {
  int i = 1, *p = &i;
  *p = __atomic_fetch_add(&i, 1, __ATOMIC_SEQ_CST);
  return i;
}

int builtin_call_arguments(void) {
  int i = 1;
  __atomic_store_n(&i, i++, __ATOMIC_SEQ_CST);
  return i;
}

int overflow_builtin_result(void) {
  int i = 1, *p = &i;
  *p = __builtin_add_overflow(1, 2, &i);
  return i;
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
// CHECK-NEXT: @aliasing_assignment: ub unsequenced-access in expression at line 160
// CHECK-NEXT: @disjoint_assignment: return i32 23
// CHECK-NEXT: @aliasing_comma_assignment: return i32 2
// CHECK-NEXT: @aliasing_call_assignment: return i32 1
// CHECK-NEXT: @aliasing_condition_assignment: return i32 5
// CHECK-NEXT: @taken_branch_assignment: ub unsequenced-access in expression at line 198
// CHECK-NEXT: @skipped_branch_assignment: return i32 9
// CHECK-NEXT: @aliasing_statement_expression: return i32 5
// CHECK-NEXT: @aliasing_subscript_update: ub unsequenced-access in expression at line 222
// CHECK-NEXT: @disjoint_subscript_update: return i32 72
// CHECK-NEXT: @aliasing_subscript_read: ub unsequenced-access in expression at line 237
// CHECK-NEXT: @disjoint_subscript_read: return i32 78
// CHECK-NEXT: @aliasing_compound: ub unsequenced-access in expression at line 252
// CHECK-NEXT: @disjoint_compound: return i32 33
// CHECK-NEXT: @compound_reads_before_comma: ub unsequenced-access in expression at line 268
// CHECK-NEXT: @aliasing_compound_subscript: ub unsequenced-access in expression at line 272
// CHECK-NEXT: @disjoint_compound_subscript: return i32 72
// CHECK-NEXT: @aliasing_chain: ub unsequenced-access in expression at line 286
// CHECK-NEXT: @disjoint_chain: return i32 3
// CHECK-NEXT: @store_through_updated_pointer: return i32 41
// CHECK-NEXT: @disjoint_bitfield_assignment: return i32 23
// CHECK-NEXT: @repeated_assignment: return i32 23
// CHECK-NEXT: @builtin_call_result: return i32 1
// CHECK-NEXT: @builtin_call_arguments: return i32 1
// CHECK-NEXT: @overflow_builtin_result: return i32 0
