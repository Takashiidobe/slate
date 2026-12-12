// arch-mode-unit: realmode.c -m16
// arch-mode-unit: long_mode.c

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}error: units realmode and long_mode build for different targets (i686-unknown-linux-gnu with -Ctarget-feature=+16bit-mode,-32bit-mode and x86_64-unknown-linux-gnu); translate them as separate projects
// CHECK-NEXT: exit: 1
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
