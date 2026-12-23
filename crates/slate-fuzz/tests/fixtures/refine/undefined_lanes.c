// REFINE-ARGS: -target x86_64-unknown-linux-gnu
typedef int V4 __attribute__((vector_size(16)));
typedef unsigned char B4 __attribute__((vector_size(4)));

static V4 hole(void) { V4 v = {1, 2, 3, 4}; return __builtin_shufflevector(v, v, 0, -1, 2, 3); }
static B4 byte_hole(void) { B4 v = {1, 2, 3, 4}; return __builtin_shufflevector(v, v, 0, -1, 2, 3); }

int picks_value(void) { return hole()[1]; }
int stays_undefined(void) { return hole()[1]; }
int loses_value(void) { return 7; }
V4 vector_picks(void) { return hole(); }
V4 vector_wrong_lane(void) { return hole(); }
V4 vector_uninitialized(void) { return hole(); }
int allowed_choice(void) { return byte_hole()[1] & 1; }
int impossible_choice(void) { return byte_hole()[1] & 1; }
int extra_behaviour(void) { return 0; }
int only_sampled(void) { return hole()[1] ^ 3; }

// CHECK: @hole: refines (1 inputs)
// CHECK-NEXT: @byte_hole: refines (1 inputs)
// CHECK-NEXT: @picks_value: refines (1 inputs)
// CHECK-NEXT: @stays_undefined: refines (1 inputs)
// CHECK-NEXT: @loses_value: violation at (): return mismatch: source i32 7, target undefined
// CHECK-NEXT: @vector_picks: refines (1 inputs)
// CHECK-NEXT: @vector_wrong_lane: violation at (): return mismatch: {{.*}}
// CHECK-NEXT: @vector_uninitialized: violation at (): return mismatch: {{.*}}
// CHECK-NEXT: @allowed_choice: refines (1 inputs)
// CHECK-NEXT: @impossible_choice: violation at (): source return i32 0, target return i32 2
// CHECK-NEXT: @extra_behaviour: violation at (): source return i32 0, target return i32 1
// CHECK-NEXT: @only_sampled: inconclusive: undefined values were only sampled
