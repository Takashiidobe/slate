int global = 3;

int reads_global(void) {
  return global;
}

int switch_statement(void) {
  int x = 1;
  switch (x) {
  case 1:
    return 4;
  }
  return 0;
}

int address_taken(void) {
  int x = 1;
  int *p = &x;
  return *p;
}

int floating(void) {
  double d = 1.5;
  return (int)d;
}

int sizeof_query(void) {
  int x = 0;
  return sizeof x;
}

int infinite_loop(void) {
  int x = 0;
  while (1)
    x ^= 1;
  return x;
}

static int forever(int n) {
  return forever(n + 1);
}

int infinite_recursion(void) {
  return forever(0);
}

// CHECK: @reads_global: unsupported: read of non-local %0
// CHECK-NEXT: @switch_statement: unsupported: switch
// CHECK-NEXT: @address_taken: unsupported: type ptr<i32>
// CHECK-NEXT: @floating: unsupported: type f64
// CHECK-NEXT: @sizeof_query: unsupported: layout query
// CHECK-NEXT: @infinite_loop: out of fuel
// CHECK-NEXT: @infinite_recursion: out of fuel
