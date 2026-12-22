int if_else(void) {
  int x = 12;
  if (x > 10)
    x = x / 2;
  else
    x = -x;
  return x;
}

int for_loop(void) {
  long long r = 1;
  for (int i = 1; i <= 20; i++)
    r *= i;
  return (int)(r % 1000003);
}

int nested_break_continue(void) {
  int sum = 0;
  for (int i = 0; i < 10; i++) {
    if (i % 2)
      continue;
    int j = 0;
    while (1) {
      if (j == i)
        break;
      sum += j;
      j++;
    }
  }
  return sum;
}

int do_while(void) {
  int x = 20, n = 0;
  do {
    x -= 3;
    n++;
  } while (x > 5);
  return x * 100 + n;
}

static int gcd(int a, int b) {
  return b ? gcd(b, a % b) : a;
}

static int fib(int n) {
  return n < 2 ? n : fib(n - 1) + fib(n - 2);
}

int calls(void) {
  return gcd(1071, 462) * 1000 + fib(15);
}

static void nothing(void) {}

int void_call(void) {
  nothing();
  return 1;
}

int early_return_in_loop(void) {
  for (int i = 0;; i++)
    if (i * i > 50)
      return i;
}

int statement_expression(void) {
  int x = ({ int y = 4; y * y; });
  return x;
}

// CHECK: @if_else: return i32 6
// CHECK-NEXT: @for_loop: return i32 511524
// CHECK-NEXT: @nested_break_continue: return i32 50
// CHECK-NEXT: @do_while: return i32 505
// CHECK-NEXT: @calls: return i32 21610
// CHECK-NEXT: @nothing: return void
// CHECK-NEXT: @void_call: return i32 1
// CHECK-NEXT: @early_return_in_loop: return i32 8
// CHECK-NEXT: @statement_expression: return i32 16
