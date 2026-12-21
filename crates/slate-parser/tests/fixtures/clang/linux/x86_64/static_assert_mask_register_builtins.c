// SLATE-FILECHECK-DEFINES DEFAULT

_Static_assert(__builtin_ia32_kandhi(3,1)==1,"");
_Static_assert(__builtin_ia32_kandnqi(1,3)==2,"");
_Static_assert(__builtin_ia32_knotqi(0)==0xff,"");
_Static_assert(__builtin_ia32_kxnorsi(0,0)==0xffffffffu,"");
_Static_assert(__builtin_ia32_kaddqi(0xff,2)==1,"");
_Static_assert(__builtin_ia32_kunpckhi(0x12,0x34)==0x1234,"");
_Static_assert(__builtin_ia32_kshiftlihi(1,15)==0x8000,"");
_Static_assert(__builtin_ia32_kshiftlihi(1,16)==0,"");
_Static_assert(__builtin_ia32_kshiftridi(0x8000000000000000ull,63)==1,"");
_Static_assert(__builtin_ia32_kmovw(7)==7,"");
_Static_assert(__builtin_ia32_kortestchi(0xff00,0xff)==1,"");
_Static_assert(__builtin_ia32_kortestzqi(0,0)==1,"");
_Static_assert(__builtin_ia32_ktestcsi(0xf0,0xff)==0,"");
_Static_assert(__builtin_ia32_ktestzdi(0xf0,0x0f)==1,"");

int marker;

// SLATE-FILECHECK-BEGIN DEFAULT
// DEFAULT: module {
// DEFAULT-NEXT:     target "x86_64-unknown-linux-gnu" {
// DEFAULT-NEXT:         endian = little;
// DEFAULT-NEXT:         pointer [size=8, align=8];
// DEFAULT-NEXT:         stack_alignment = 16;
// DEFAULT-NEXT:         long_double = f80;
// DEFAULT-NEXT:         storage bool [size=1, align=1];
// DEFAULT-NEXT:         storage i8, u8 [size=1, align=1];
// DEFAULT-NEXT:         storage i16, u16 [size=2, align=2];
// DEFAULT-NEXT:         storage i32, u32 [size=4, align=4];
// DEFAULT-NEXT:         storage i64, u64 [size=8, align=8];
// DEFAULT-NEXT:         storage i128, u128 [size=16, align=16];
// DEFAULT-NEXT:         storage bf16 [size=2, align=2];
// DEFAULT-NEXT:         storage f16 [size=2, align=2];
// DEFAULT-NEXT:         storage f32 [size=4, align=4];
// DEFAULT-NEXT:         storage f64 [size=8, align=8];
// DEFAULT-NEXT:         storage f80 [size=16, align=16];
// DEFAULT-NEXT:         storage f128 [size=16, align=16];
// DEFAULT-NEXT:         storage d32 [size=4, align=4];
// DEFAULT-NEXT:         storage d64 [size=8, align=8];
// DEFAULT-NEXT:         storage d128 [size=16, align=16];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     atomic_layout = promote;
// DEFAULT-NEXT:     global %[[VALUE_marker:[0-9]+]] marker: i32 [storage=static] [linkage=external];
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
