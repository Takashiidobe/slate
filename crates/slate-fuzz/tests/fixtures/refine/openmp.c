// REFINE-ARGS: -target x86_64-unknown-linux-gnu -fopenmp
int omp_get_thread_num(void);

int serial_sum(int n) {
  int a[4], sum = 0;
#pragma omp parallel for num_threads(2)
  for (int i = 0; i < 4; i++)
    a[i] = i * (n & 7);
  for (int i = 0; i < 4; i++)
    sum += a[i];
  return sum;
}
int fixes_the_schedule(void) {
  int owner[2];
#pragma omp parallel for num_threads(2) schedule(dynamic)
  for (int i = 0; i < 2; i++)
    owner[i] = omp_get_thread_num();
  return owner[0] * 2 + owner[1];
}
int adds_a_race(void) {
  int n[2] = {0};
#pragma omp parallel num_threads(2)
  n[omp_get_thread_num()]++;
  return n[0] + n[1];
}

// CHECK: @serial_sum: refines (2101 inputs)
// CHECK-NEXT: @fixes_the_schedule: refines (1 inputs)
// CHECK-NEXT: @adds_a_race: violation at (): source return i32 2, target ub data-race in update<i32> at line 8
