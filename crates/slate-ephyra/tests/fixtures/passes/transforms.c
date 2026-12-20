// PASSES-ARGS: --pipeline --passes truth-canonicalize,inline-temps,temp-copies,const-fold,dead-temporaries,decl-init,truth-locals

int bool_roundtrip(int a, int b) {
  int found = 0;
  if (!(a < b)) {
    found = 1;
  }
  return found ? 1 : 0;
}

int const_cast(unsigned char x) {
  char c = 200;
  return (int)x + c;
}

int temp_flow(int x, int y) {
  int t = x && y;
  return !t;
}

// CHECK: truth-canonicalize [after] (changed):
// CHECK-NEXT:   @bool_roundtrip: refines ({{.*}})
// CHECK-NEXT:   @const_cast: refines ({{.*}})
// CHECK-NEXT:   @temp_flow: refines ({{.*}})
// CHECK: inline-temps [after] ({{changed|unchanged}}):
// CHECK-NEXT:   @bool_roundtrip: refines ({{.*}})
// CHECK-NEXT:   @const_cast: refines ({{.*}})
// CHECK-NEXT:   @temp_flow: refines ({{.*}})
// CHECK: temp-copies [after] ({{changed|unchanged}}):
// CHECK-NEXT:   @bool_roundtrip: refines ({{.*}})
// CHECK-NEXT:   @const_cast: refines ({{.*}})
// CHECK-NEXT:   @temp_flow: refines ({{.*}})
// CHECK: const-fold [after] (changed):
// CHECK-NEXT:   @bool_roundtrip: refines ({{.*}})
// CHECK-NEXT:   @const_cast: refines ({{.*}})
// CHECK-NEXT:   @temp_flow: refines ({{.*}})
// CHECK: dead-temporaries [after] ({{changed|unchanged}}):
// CHECK-NEXT:   @bool_roundtrip: refines ({{.*}})
// CHECK-NEXT:   @const_cast: refines ({{.*}})
// CHECK-NEXT:   @temp_flow: refines ({{.*}})
// CHECK: decl-init [after] ({{changed|unchanged}}):
// CHECK-NEXT:   @bool_roundtrip: refines ({{.*}})
// CHECK-NEXT:   @const_cast: refines ({{.*}})
// CHECK-NEXT:   @temp_flow: refines ({{.*}})
// CHECK: truth-locals [after] (changed):
// CHECK-NEXT:   @bool_roundtrip: refines ({{.*}})
// CHECK-NEXT:   @const_cast: refines ({{.*}})
// CHECK-NEXT:   @temp_flow: refines ({{.*}})
