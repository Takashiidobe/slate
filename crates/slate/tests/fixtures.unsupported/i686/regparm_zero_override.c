/* { dg-options "-mregparm=3" } */
int stack(int x) __attribute__((regparm(0)));
int stack(int x) { return x; }

int main(void) { return stack(1) != 1; }
