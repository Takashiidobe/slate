// arch-mode-unit: long_mode.c -nostdinc -ffreestanding -mcmodel=kernel -fno-PIE -mno-red-zone -mno-sse -mno-sse2 -mno-mmx -mno-80387 -fcf-protection=branch -mretpoline-external-thunk -mindirect-branch-cs-prefix -mfunction-return=thunk-extern
// arch-mode-unit: realmode.c -nostdinc -ffreestanding -mno-red-zone -mno-sse -mno-sse2 -mno-mmx -mno-80387 -fcf-protection=branch -mretpoline-external-thunk -mindirect-branch-cs-prefix -mfunction-return=thunk-extern -fpic

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}error: units long_mode and realmode build for different targets (x86_64-unknown-none with -Crelocation-model=static -Zcf-protection=branch -Zretpoline-external-thunk -Zfunction-return=thunk-extern -Zindirect-branch-cs-prefix -Ctarget-feature=-x87 -Zmerge-functions=disabled -Zplt=yes -Zunstable-options -Cpanic=immediate-abort and x86_64-unknown-none with -Ccode-model=small -Crelocation-model=pic -Zcf-protection=branch -Zretpoline-external-thunk -Zfunction-return=thunk-extern -Zindirect-branch-cs-prefix -Ctarget-feature=-x87 -Zmerge-functions=disabled -Zplt=yes -Zunstable-options -Cpanic=immediate-abort); translate them as separate projects
// CHECK-NEXT: exit: 1
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
