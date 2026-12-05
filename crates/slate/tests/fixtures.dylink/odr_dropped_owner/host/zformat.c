#include <stdio.h>

const char *format_sum(int value) {
  static char text[32];
  snprintf(text, sizeof text, "sum %d", value);
  return text;
}
