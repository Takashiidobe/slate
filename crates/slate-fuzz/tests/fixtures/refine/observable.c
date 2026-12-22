static int left, right;
int state;
int *published;

struct Pair { unsigned char first, second; };

int *address(void) { return &left; }
struct Pair aggregate(void) { return (struct Pair){17, 42}; }
int change_global(void) { state = 42; return 0; }
void publish_pointer(void) { published = &left; }
int *return_or_trap(void) { return &left; }
void unchanged(void) { state = 42; published = &left; }

// CHECK: @address: violation at (): return mismatch: source ptr(Some(Global("left"))+0), target ptr(Some(Global("right"))+0)
// CHECK-NEXT: @aggregate: violation at (): return mismatch: source bytes[11 2a], target bytes[11 2b]
// CHECK-NEXT: @change_global: violation at (): global @state memory mismatch
// CHECK-NEXT: @publish_pointer: violation at (): global @published memory mismatch
// CHECK-NEXT: @return_or_trap: violation at (): source return ptr(Some(Global("left"))+0), target trap in __builtin_trap<void> at line 11
// CHECK-NEXT: @unchanged: refines (1 inputs)
