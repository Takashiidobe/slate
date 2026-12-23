// INTERP-ONLY
// INTERP-ARGS: -target x86_64-unknown-linux-gnu -fopenmp
int omp_get_thread_num(void);
int omp_get_num_threads(void);
int omp_get_max_threads(void);
int omp_in_parallel(void);
int omp_get_level(void);
void omp_set_num_threads(int);

static int digits(const int *a, int n) {
  int r = 0;
  for (int i = 0; i < n; i++)
    r = r * 10 + a[i];
  return r;
}

int team(void) {
  int seen[3] = {0};
#pragma omp parallel num_threads(3)
  seen[omp_get_thread_num()] = omp_get_num_threads();
  return digits(seen, 3);
}
int private_data(void) {
  int out[2], p = 5, f = 6;
#pragma omp parallel num_threads(2) private(p) firstprivate(f)
  {
    p = omp_get_thread_num();
    f += p;
    out[p] = f;
  }
  return digits(out, 2) * 100 + p * 10 + f;
}
int condition_is_false(void) {
  int n = 0, active = 9;
#pragma omp parallel if (n) num_threads(4)
  {
    n = omp_get_num_threads();
    active = omp_in_parallel() * 10 + omp_get_level();
  }
  return n * 10 + active;
}
int static_blocks(void) {
  int owner[7];
#pragma omp parallel for num_threads(3) schedule(static)
  for (int i = 0; i < 7; i++)
    owner[i] = omp_get_thread_num();
  return digits(owner, 7);
}
int static_chunks(void) {
  int owner[7];
#pragma omp parallel for num_threads(2) schedule(static, 2)
  for (int i = 0; i < 7; i++)
    owner[i] = omp_get_thread_num() + 1;
  return digits(owner, 7);
}
int barrier_after_loop(void) {
  int a[4], b[4];
#pragma omp parallel num_threads(2)
  {
#pragma omp for
    for (int i = 0; i < 4; i++)
      a[i] = i + 1;
#pragma omp for
    for (int i = 0; i < 4; i++)
      b[i] = a[3 - i];
  }
  return digits(b, 4);
}
int dynamic_covers_each_iteration(void) {
  int a[5] = {0};
#pragma omp parallel for num_threads(2) schedule(dynamic, 2)
  for (int i = 0; i < 5; i++)
    a[i] += i + 1;
  return digits(a, 5);
}
int collapsed(void) {
  int a[2][3], owner[2][3];
#pragma omp parallel for collapse(2) num_threads(2)
  for (int i = 0; i < 2; i++)
    for (int j = 2; j >= 0; j--) {
      if (j == 1) {
        a[i][j] = 0;
        continue;
      }
      a[i][j] = i * 3 + j;
    }
  return digits(&a[0][0], 3) * 1000 + digits(&a[1][0], 3);
}
int pointer_and_unsigned_loops(void) {
  int a[6] = {0};
#pragma omp parallel num_threads(2)
  {
    int *p;
#pragma omp for
    for (p = a; p < a + 6; p += 2)
      *p = 1;
#pragma omp for nowait
    for (unsigned u = 5; u > 0; u -= 2)
      a[u] = 2;
  }
  return digits(a, 6);
}
static _Thread_local int mine = 3;
int thread_local_copies(void) {
  int out[2];
  mine = 4;
#pragma omp parallel num_threads(2)
  {
    mine += 1;
    out[omp_get_thread_num()] = mine;
  }
  return digits(out, 2) * 10 + mine;
}
int atomic_counter(void) {
  _Atomic int n = 0;
#pragma omp parallel num_threads(2)
  {
    n++;
    n += 2;
  }
  return n;
}
int nested_region(void) {
  int inner[2], level[2];
#pragma omp parallel num_threads(2)
  {
    int me = omp_get_thread_num();
#pragma omp parallel num_threads(2)
    {
      inner[me] = omp_get_num_threads();
      level[me] = omp_get_level();
    }
  }
  return digits(inner, 2) * 100 + digits(level, 2);
}
static void fill(int *a, int n) {
#pragma omp for
  for (int i = 0; i < n; i++)
    a[i] = i + omp_get_thread_num();
}
int orphaned_loop(void) {
  int a[4], b[4];
  fill(a, 4);
#pragma omp parallel num_threads(2)
  fill(b, 4);
  return digits(a, 4) * 10000 + digits(b, 4);
}
int variable_length_array(void) {
  int n = 3;
  int a[n];
#pragma omp parallel for num_threads(2)
  for (int i = 0; i < n; i++)
    a[i] = (int)(sizeof a / sizeof a[0]) + i;
  return digits(a, n);
}
int spins_on_a_flag(void) {
  _Atomic int ready = 0, seen = 0;
#pragma omp parallel num_threads(2)
  {
    if (omp_get_thread_num() == 1)
      ready = 7;
    else {
      while (!ready)
        ;
      seen = ready;
    }
  }
  return seen;
}
int set_team_size(void) {
  int n = 0, before = omp_get_max_threads();
  omp_set_num_threads(4);
#pragma omp parallel for
  for (int i = 0; i < 1; i++)
    n = omp_get_num_threads();
  omp_set_num_threads(before);
  return n;
}

int race_on_counter(void) {
  int n = 0;
#pragma omp parallel num_threads(2)
  n++;
  return n;
}
int race_without_barrier(void) {
  int a[2] = {0}, sum[2];
#pragma omp parallel num_threads(2)
  {
#pragma omp for nowait
    for (int i = 0; i < 2; i++)
      a[i] = 1;
    sum[omp_get_thread_num()] = a[0] + a[1];
  }
  return sum[0];
}
int depends_on_order(void) {
  _Atomic int turn = 0;
  int first = 0;
#pragma omp parallel num_threads(2)
  {
    int mine = turn++;
    if (mine == 0)
      first = omp_get_thread_num();
  }
  return first;
}
int one_thread_skips_the_loop(void) {
  int a[2];
#pragma omp parallel num_threads(2)
  if (omp_get_thread_num()) {
#pragma omp for
    for (int i = 0; i < 2; i++)
      a[i] = 0;
  }
  return 0;
}
int step_goes_the_wrong_way(void) {
  int step = -1, n = 0;
#pragma omp parallel for num_threads(1)
  for (int i = 0; i < 4; i += step)
    n = i;
  return n;
}

// CHECK: @team: return i32 333
// CHECK-NEXT: @private_data: return i32 6756
// CHECK-NEXT: @condition_is_false: return i32 11
// CHECK-NEXT: @static_blocks: return i32 1122
// CHECK-NEXT: @static_chunks: return i32 1122112
// CHECK-NEXT: @barrier_after_loop: return i32 4321
// CHECK-NEXT: @dynamic_covers_each_iteration: return i32 12345
// CHECK-NEXT: @collapsed: return i32 2305
// CHECK-NEXT: @pointer_and_unsigned_loops: return i32 121212
// CHECK-NEXT: @thread_local_copies: return i32 545
// CHECK-NEXT: @atomic_counter: unspecified: return i32 6 | ...
// CHECK-NEXT: @nested_region: return i32 1122
// CHECK-NEXT: @orphaned_loop: return i32 1230134
// CHECK-NEXT: @variable_length_array: return i32 345
// CHECK-NEXT: @spins_on_a_flag: unspecified: return i32 7 | ...
// CHECK-NEXT: @set_team_size: return i32 4
// CHECK-NEXT: @race_on_counter: ub data-race in update<i32> at line 183
// CHECK-NEXT: @race_without_barrier: ub data-race in store<i32> at line 192
// CHECK-NEXT: @depends_on_order: unspecified: return i32 0 | return i32 1 | ...
// CHECK-NEXT: @one_thread_skips_the_loop: ub team-mismatch in omp for
// CHECK-NEXT: @step_goes_the_wrong_way: ub parallel-loop in omp for<i32> at line 221
