// INTERP-ONLY
// INTERP-ARGS: --flavor=gcc -target x86_64-unknown-linux-gnu

static int captures(int k) {
  int t = 1;
  int arr[3] = {1, 2, 3};
  int add(int x) {
    t += x;
    return t + k + arr[1];
  }
  add(3);
  return add(4) * 100 + t;
}
int by_reference(void) { return captures(10); }

static int fibonacci(int n) {
  int calls = 0;
  int fib(int m) {
    calls++;
    return m < 2 ? m : fib(m - 1) + fib(m - 2);
  }
  int r = fib(n);
  return r * 100 + calls;
}
int recursion(void) { return fibonacci(6); }

int address_without_captures(void) {
  int square(int x) { return x * x; }
  int (*p)(int) = square;
  return p(5);
}

static int parity(int n) {
  int calls = 0;
  auto int odd(int);
  int even(int m) {
    calls++;
    return m ? odd(m - 1) : 1;
  }
  int odd(int m) {
    calls++;
    return m ? even(m - 1) : 0;
  }
  return even(n) * 100 + calls;
}
int mutual_recursion(void) { return parity(4); }

int two_levels(void) {
  int a = 1;
  int f(void) {
    int b = 2;
    int g(void) {
      a += b;
      return a;
    }
    return g() + b;
  }
  return f() * 10 + a;
}

static int outer(int n) {
  int mine(void) { return n; }
  return n ? outer(n - 1) * 10 + mine() : 0;
}
int own_activation(void) { return outer(3); }

static int plus(int (*f)(int), int x) { return f(x); }
int trampoline(void) {
  int seen = 0;
  int note(int x) {
    seen += x;
    return seen;
  }
  int (*p)(int) = note;
  return plus(note, 3) * 100 + plus(p, 4) * 10 + (p == note);
}

static int variable(int n) {
  int a[n][n];
  int set(void) {
    a[1][1] = 6;
    return a[1][1] + 1;
  }
  return set() * 10 + a[1][1];
}
int variable_array(void) { return variable(3); }

// CHECK: @by_reference: return i32 2008
// CHECK-NEXT: @recursion: return i32 825
// CHECK-NEXT: @address_without_captures: return i32 25
// CHECK-NEXT: @mutual_recursion: return i32 105
// CHECK-NEXT: @two_levels: return i32 53
// CHECK-NEXT: @own_activation: return i32 123
// CHECK-NEXT: @trampoline: return i32 371
// CHECK-NEXT: @variable_array: return i32 76
