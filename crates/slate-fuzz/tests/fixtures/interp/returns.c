// INTERP-ONLY
// INTERP-ARGS: -target x86_64-unknown-linux-gnu

static int values[] = {17, 42};
static int identity(int x) { return x; }

struct Pair { unsigned char first, second; };
struct Padded { unsigned char tag; unsigned int value; };
struct WithPtr { int *value; };

int *null_ptr(void) { return 0; }
int *global_element(void) { return &values[1]; }
int (*function_pointer(void))(int) { return identity; }
struct Pair pair(void) { return (struct Pair){17, 42}; }
struct Padded padded(void) {
  struct Padded result;
  result.tag = 17;
  result.value = 42;
  return result;
}
struct WithPtr with_pointer(void) { return (struct WithPtr){&values[1]}; }

// CHECK: @null_ptr: return null
// CHECK-NEXT: @global_element: return ptr(Some(Global("values"))+4)
// CHECK-NEXT: @function_pointer: return ptr(Some(Function("identity"))+0)
// CHECK-NEXT: @pair: return bytes[11 2a]
// CHECK-NEXT: @padded: return bytes[11 ?? ?? ?? 2a 00 00 00]
// CHECK-NEXT: @with_pointer: return bytes[ptr(Global("values")+4)[0] ptr(Global("values")+4)[1] ptr(Global("values")+4)[2] ptr(Global("values")+4)[3] ptr(Global("values")+4)[4] ptr(Global("values")+4)[5] ptr(Global("values")+4)[6] ptr(Global("values")+4)[7]]
