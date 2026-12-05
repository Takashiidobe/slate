#include <stdio.h>
#include <string.h>

struct reader {
  unsigned char *next;
  unsigned       have;
};

// @check-fn-begin
static void take(struct reader *state, char *buf, unsigned n, int fill) {
  memcpy(buf, state->next, n);
  memmove(buf + 1, buf, n - 1);
  memset(buf + n, fill, 2);
  memcpy((void *)buf, (const void *)state->next, (size_t)1);
  state->next += n;
  state->have -= n;
}
// @check-fn-end

int main(void) {
  unsigned char  data[8] = {'a', 'b', 'c', 'd', 'e', 'f', 'g', 'h'};
  struct reader  state   = {data, 8};
  char           out[8]  = {0};
  struct reader *s       = &state;
  take(s, out, 4, 'z');
  out[6] = 0;
  printf("%s %u %c\n", out, state.have, *state.next);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK-LABEL: {{^}}fn take(state: *mut reader, buf: *mut i8, n: u32, fill: i32) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             (*state).next as *const u8,
// CHECK-NEXT:             buf as *mut u8,
// CHECK-NEXT:             n as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy(
// CHECK-NEXT:             buf as *const u8,
// CHECK-NEXT:             buf.add(1) as *mut u8,
// CHECK-NEXT:             n.wrapping_sub(1) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_bytes(buf.add(n as usize) as *mut u8, fill as u8, 2 as usize)
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             ((*state).next as *const ()) as *const u8,
// CHECK-NEXT:             (buf as *mut ()) as *mut u8,
// CHECK-NEXT:             (1i32 as u64) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (*state).next = (*state).next.add(n as usize);
// CHECK-NEXT:         (*state).have = (*state).have.wrapping_sub(n);
// CHECK-NEXT:     }
// CHECK: {{^}}}
// SLATE-FILECHECK-END
