#include <stdio.h>

__attribute__((sseregparm)) long double scale(double by, long double value);

int main(void) {
  printf("%.2Lf\n", scale(1.5, 3.0L));
  return 0;
}

__attribute__((sseregparm)) long double scale(double by, long double value) {
  return value * by;
}
