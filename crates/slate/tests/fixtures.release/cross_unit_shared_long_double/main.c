#include <stdio.h>
#include "api.h"

static long double twice(long double value) { return value * 2; }

int main(void) {
    struct meter meter = {1, 2.5L};
    struct meter *ref = &meter;
    struct meter other = {2, 4.0L};
    printf("%d\n", meter_name(&ref, "meter"));
    meter_scale(&meter, 3.0L);
    printf("%ld %.2Lf %d\n", meter.count, meter.scale, meter_less(&meter, &other));
    long double parsed = 0;
    int first = parse("abc", &parsed);
    parsed += 0.25L;
    printf("%d %.2Lf\n", first, parsed);
    long double values[3] = {1.5L, 2.5L, -parsed};
    printf("%.2Lf %d\n", total(values, 3), measure(values, 3));
    long double _Complex z = 4.0L;
    printf("%d\n", complex_name(&z, "complex"));
    struct buffer buffer = {0, 0, {0}};
    buffer_add(&buffer, "text");
    printf("%d %s\n", buffer.size, buffer.data);
    buffer.init.n = 1.25L;
    printf("%.2Lf %d\n", buffer.init.n, (int)sizeof(buffer));
    struct hooks hooks = {twice, 0};
    printf("%d\n", hooks_run(&hooks, "run"));
    printf("%d\n", hidden_name(hidden_new(), "hidden"));
    printf("%d\n", plain_record("plain"));
    return 0;
}
