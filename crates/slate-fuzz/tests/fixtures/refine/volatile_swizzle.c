// REFINE-ARGS: -target x86_64-unknown-linux-gnu
typedef int V4 __attribute__((ext_vector_type(4)));
typedef int V2 __attribute__((ext_vector_type(2)));

volatile V4 a = {1, 2, 3, 4}, b = {5, 6, 7, 8};

int same_vector_read(void) { V2 v = a.xz; return 0; }
int read_removed(void) { V2 v = a.xz; return 0; }
int read_other_vector(void) { V2 v = a.xz; return 0; }
int reads_reordered(void) { V2 v = a.xz; V2 w = b.xz; return 0; }
void nested_write(void) { a.hi.yx = (V2){7, 9}; }
void wrong_lane(void) { a.zx = (V2){7, 9}; a = (V4){0, 0, 0, 0}; }
void split_write(void) { a.xz = (V2){7, 9}; }

// CHECK: @same_vector_read: refines (1 inputs)
// CHECK-NEXT: @read_removed: violation at (): observable trace mismatch at event 0: source Some(VolatileRead { target: Some(Global("a")), offset: 0, size: 16 }), target None
// CHECK-NEXT: @read_other_vector: violation at (): observable trace mismatch at event 0: source Some(VolatileRead { target: Some(Global("a")), offset: 0, size: 16 }), target Some(VolatileRead { target: Some(Global("b")), offset: 0, size: 16 })
// CHECK-NEXT: @reads_reordered: violation at (): observable trace mismatch at event 0: source Some(VolatileRead { target: Some(Global("a")), offset: 0, size: 16 }), target Some(VolatileRead { target: Some(Global("b")), offset: 0, size: 16 })
// CHECK-NEXT: @nested_write: refines (1 inputs)
// CHECK-NEXT: @wrong_lane: violation at (): observable trace mismatch at event 1: {{.*}}
// CHECK-NEXT: @split_write: violation at (): observable trace mismatch at event 0: {{.*}}
