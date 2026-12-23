void exit(int);
void abort(void);
volatile int v;

int same_status(void) { exit(3); }
int other_status(void) { exit(4); }
int abort_is_not_exit(void) { exit(1); }
int return_is_not_exit(void) { return 0; }
int drops_volatile_write(void) { exit(3); }
