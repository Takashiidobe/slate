/* { dg-additional-options "-mfloat-abi=soft" } */
int printf(const char *format, ...);

static float twice(float value) {
    return value * 2.0f;
}

int main(void) {
    float (*volatile scale)(float) = twice;
    printf("%g\n", scale(3.0f));
    return 0;
}
