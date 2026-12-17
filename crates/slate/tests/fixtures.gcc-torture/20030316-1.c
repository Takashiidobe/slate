/* PR target/9164 */
/* The comparison operand was sign extended erraneously.  */

void abort(void);

int main(void) {
#if __SIZEOF_LONG__ >= 8
  long j = 0x40000000;
  if ((unsigned int)(0x40000000 + j) < 0L)
    abort();
#endif

  return 0;
}
