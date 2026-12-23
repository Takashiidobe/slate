typedef int V4 __attribute__((vector_size(16)));
typedef unsigned char B4 __attribute__((vector_size(4)));

static V4 hole(void) { V4 v = {1, 2, 3, 4}; return __builtin_shufflevector(v, v, 0, -1, 2, 3); }
static B4 byte_hole(void) { B4 v = {1, 2, 3, 4}; return __builtin_shufflevector(v, v, 0, -1, 2, 3); }

int picks_value(void) { return 123; }
int stays_undefined(void) { return hole()[1]; }
int loses_value(void) { return hole()[1]; }
V4 vector_picks(void) { return (V4){1, 99, 3, 4}; }
V4 vector_wrong_lane(void) { return (V4){1, 99, 4, 4}; }
V4 vector_uninitialized(void) { V4 v; v[0] = 1; v[2] = 3; v[3] = 4; return v; }
int allowed_choice(void) { return 1; }
int impossible_choice(void) { return 2; }
int extra_behaviour(void) { return byte_hole()[1] & 1; }
int only_sampled(void) { return 12345; }
