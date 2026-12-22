static int left, right;
int state;
int *published;

struct Pair { unsigned char first, second; };

int *address(void) { return &right; }
struct Pair aggregate(void) { return (struct Pair){17, 43}; }
int change_global(void) { state = 43; return 0; }
void publish_pointer(void) { published = &right; }
int *return_or_trap(void) { __builtin_trap(); return &left; }
void unchanged(void) { state = 42; published = &left; }
