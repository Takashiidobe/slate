struct Counter { _Atomic int hits; };
typedef int v4 __attribute__((vector_size(16)));
struct Lanes { v4 lanes; };
int atomic_field(void) { struct Counter c; return 0; }
int vector_field(void) { struct Lanes l; return 0; }

// LIFT: // @atomic_field: not lifted: atomic qualifier
// LIFT-NEXT: // @vector_field: not lifted: type vector<i32, 4>
