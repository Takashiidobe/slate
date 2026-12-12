// arch-mode-unit: packed_read.c --target=aarch64-linux-gnu -mstrict-align
// arch-mode-unit: long_mode.c --target=aarch64-linux-gnu

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}error: units packed_read and long_mode build for different targets (aarch64-unknown-linux-gnu with -Ctarget-feature=+strict-align and aarch64-unknown-linux-gnu); translate them as separate projects
// CHECK-NEXT: exit: 1
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
