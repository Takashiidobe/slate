int pick(int x) {
  switch (x) {
  case 1:
    return 4;
  }
  return 0;
}

// CHECK: @pick: inconclusive: switch
