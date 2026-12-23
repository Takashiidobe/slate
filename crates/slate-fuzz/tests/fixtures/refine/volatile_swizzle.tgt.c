typedef int V4 __attribute__((ext_vector_type(4)));
typedef int V2 __attribute__((ext_vector_type(2)));

volatile V4 a = {1, 2, 3, 4}, b = {5, 6, 7, 8};

int same_vector_read(void) { V2 v = a.wy; return 0; }
int read_removed(void) { return 0; }
int read_other_vector(void) { V2 v = b.xz; return 0; }
int reads_reordered(void) { V2 w = b.xz; V2 v = a.xz; return 0; }
void nested_write(void) { a.wz = (V2){7, 9}; }
void wrong_lane(void) { a.xz = (V2){7, 9}; a = (V4){0, 0, 0, 0}; }
void split_write(void) { a.x = 7; a.z = 9; }
