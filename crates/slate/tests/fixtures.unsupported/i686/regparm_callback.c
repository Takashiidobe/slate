typedef int __attribute__((regparm(2))) callback(int);

int invoke(callback *f, int x) { return f(x); }

int main(void) { return 0; }
