int omp_get_thread_num(void);

int serial_sum(int n) { return 6 * (n & 7); }
int fixes_the_schedule(void) { return 1; }
int adds_a_race(void) {
  int n = 0;
#pragma omp parallel num_threads(2)
  n++;
  return n;
}
