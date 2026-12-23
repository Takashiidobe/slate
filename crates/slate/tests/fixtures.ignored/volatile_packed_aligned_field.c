/* SLATE: a volatile field at a misaligned offset needs one unaligned load or
 store even when `aligned` raises the record's own alignment. See
 volatile_packed_field.c (slate-yar4.113). */
struct __attribute__((packed, aligned(16))) S { char pad; volatile int x; };
struct S s;
int main(void) { s.x = 7; return s.x != 7; }
