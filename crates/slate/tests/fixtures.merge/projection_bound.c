// merge-features: f0 f1 f2 f3 f4 f5 f6 f7 f8 f9
// merge-expect-exit: 1

int main(void) { return 0; }

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}error: --check-projection all needs 2048 whole-project translations, the limit is 1024; pass a count to sample instead
// CHECK-NEXT: exit: 1
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
