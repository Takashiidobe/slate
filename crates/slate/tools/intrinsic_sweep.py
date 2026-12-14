#!/usr/bin/env python3
"""Translate one probe per commonly used intrinsic on every target and flavor.

Each probe is a one-function C file calling a single intrinsic. A probe runs
through `slate translate` only when the real compiler for that configuration
accepts it, so intrinsics a target or flavor does not have are reported as
n/a instead of failures. Run from the workspace root after a release build:

    python3 crates/slate/tools/intrinsic_sweep.py
    python3 crates/slate/tools/intrinsic_sweep.py --only armv7 --json out.json
"""

import argparse
import collections
import concurrent.futures
import json
import os
import pathlib
import re
import shutil
import subprocess
import tempfile

ROOT = pathlib.Path(__file__).resolve().parents[3]
CL = ROOT / "crates/slate-parser/tools/cl.exe"

X86_FLAGS = [
    "-march=x86-64-v4",
    "-maes",
    "-mpclmul",
    "-msha",
    "-mrdrnd",
    "-mrdseed",
    "-mf16c",
    "-mfma",
    "-mbmi",
    "-mbmi2",
    "-mlzcnt",
    "-mpopcnt",
    "-madx",
    "-mrtm",
    "-mcrc32",
]
A64_FLAGS = ["-march=armv8.2-a+crc+crypto+dotprod"]
A32_V7_FLAGS = ["-march=armv7-a", "-mfpu=neon", "-mfloat-abi=hard"]
A32_V8_FLAGS = ["-march=armv8-a", "-mfpu=crypto-neon-fp-armv8", "-mfloat-abi=hard"]
MSVC_FLAGS = ["/arch:AVX2"]

CONFIGS = [
    ("x86", "x86_64-unknown-linux-gnu", "clang", ["clang", "--target=x86_64-linux-gnu"], X86_FLAGS),
    ("x86", "x86_64-unknown-linux-gnu", "gcc", ["gcc"], X86_FLAGS),
    ("x86", "i686-unknown-linux-gnu", "clang", ["clang", "--target=i686-linux-gnu"], X86_FLAGS),
    ("x86", "i686-unknown-linux-gnu", "gcc", ["gcc", "-m32"], X86_FLAGS),
    ("msvc", "x86_64-pc-windows-msvc", "msvc", ["msvc", "x64"], MSVC_FLAGS),
    ("msvc", "i686-pc-windows-msvc", "msvc", ["msvc", "x86"], MSVC_FLAGS),
    ("arm", "aarch64-unknown-linux-gnu", "clang", ["clang", "--target=aarch64-linux-gnu"], A64_FLAGS),
    ("arm", "aarch64-unknown-linux-gnu", "gcc", ["aarch64-linux-gnu-gcc"], A64_FLAGS),
    ("arm", "armv7-unknown-linux-gnueabihf", "clang", ["clang", "--target=armv7a-linux-gnueabihf"], A32_V7_FLAGS),
    ("arm", "armv7-unknown-linux-gnueabihf", "gcc", ["arm-none-eabi-gcc"], A32_V7_FLAGS),
    ("arm", "armv7-unknown-linux-gnueabihf", "clang", ["clang", "--target=armv7a-linux-gnueabihf"], A32_V8_FLAGS),
    ("arm", "armv7-unknown-linux-gnueabihf", "gcc", ["arm-none-eabi-gcc"], A32_V8_FLAGS),
]

HEADERS = {
    "x86": ["immintrin.h", "x86intrin.h", "cpuid.h", "stdint.h"],
    "msvc": ["intrin.h", "immintrin.h", "stdint.h"],
    "arm": ["arm_acle.h", "arm_neon.h", "stdint.h"],
}

SSE_COMMON = {
    "_mm_movemask_epi8": "_mm_movemask_epi8(_mm_set1_epi8((char)b))",
    "_mm_shuffle_epi8": "_mm_cvtsi128_si32(_mm_shuffle_epi8(_mm_set1_epi32(b), _mm_setzero_si128()))",
    "_mm_shuffle_epi32": "_mm_cvtsi128_si32(_mm_shuffle_epi32(_mm_set_epi32(1, 2, 3, (int)b), 0x1b))",
    "_mm_shuffle_ps": "(uint32_t)_mm_cvtss_f32(_mm_shuffle_ps(_mm_set1_ps(1), _mm_set1_ps(2), 0x44))",
    "_mm_unpacklo_epi8": "_mm_cvtsi128_si32(_mm_unpacklo_epi8(_mm_set1_epi8(1), _mm_set1_epi8((char)b)))",
    "_mm_packus_epi16": "_mm_cvtsi128_si32(_mm_packus_epi16(_mm_set1_epi16((short)b), _mm_set1_epi16(3)))",
    "_mm_mullo_epi32": "_mm_cvtsi128_si32(_mm_mullo_epi32(_mm_set1_epi32(b), _mm_set1_epi32(3)))",
    "_mm_madd_epi16": "_mm_cvtsi128_si32(_mm_madd_epi16(_mm_set1_epi16((short)b), _mm_set1_epi16(3)))",
    "_mm_maddubs_epi16": "_mm_cvtsi128_si32(_mm_maddubs_epi16(_mm_set1_epi8((char)b), _mm_set1_epi8(3)))",
    "_mm_sad_epu8": "_mm_cvtsi128_si32(_mm_sad_epu8(_mm_set1_epi8((char)b), _mm_setzero_si128()))",
    "_mm_min_epu8/_mm_max_epi16": "_mm_cvtsi128_si32(_mm_max_epi16(_mm_min_epu8(_mm_set1_epi8((char)b), _mm_set1_epi8(9)), _mm_set1_epi16(2)))",
    "_mm_cmpeq_epi8": "_mm_movemask_epi8(_mm_cmpeq_epi8(_mm_set1_epi8((char)b), _mm_setzero_si128()))",
    "_mm_cmplt_ps": "_mm_movemask_ps(_mm_cmplt_ps(_mm_set1_ps(1), _mm_set1_ps(2)))",
    "_mm_blendv_epi8": "_mm_cvtsi128_si32(_mm_blendv_epi8(_mm_set1_epi8(1), _mm_set1_epi8(2), _mm_set1_epi8((char)b)))",
    "_mm_blend_epi16": "_mm_cvtsi128_si32(_mm_blend_epi16(_mm_set1_epi16(1), _mm_set1_epi16((short)b), 0x0f))",
    "_mm_insert_epi32/_mm_extract_epi32": "_mm_extract_epi32(_mm_insert_epi32(_mm_setzero_si128(), (int)b, 2), 2)",
    "_mm_extract_epi16": "_mm_extract_epi16(_mm_set1_epi16((short)b), 3)",
    "_mm_alignr_epi8": "_mm_cvtsi128_si32(_mm_alignr_epi8(_mm_set1_epi8(1), _mm_set1_epi8((char)b), 3))",
    "_mm_srli_epi32/_mm_slli_si128": "_mm_cvtsi128_si32(_mm_slli_si128(_mm_srli_epi32(_mm_set1_epi32(b), 3), 4))",
    "_mm_sll_epi64": "_mm_cvtsi128_si32(_mm_sll_epi64(_mm_set1_epi32(b), _mm_cvtsi32_si128(3)))",
    "_mm_srai_epi16": "_mm_cvtsi128_si32(_mm_srai_epi16(_mm_set1_epi16((short)b), 3))",
    "_mm_avg_epu8": "_mm_cvtsi128_si32(_mm_avg_epu8(_mm_set1_epi8((char)b), _mm_set1_epi8(3)))",
    "_mm_adds_epu8/_mm_subs_epi16": "_mm_cvtsi128_si32(_mm_subs_epi16(_mm_adds_epu8(_mm_set1_epi8((char)b), _mm_set1_epi8(3)), _mm_set1_epi16(1)))",
    "_mm_cvtepu8_epi32": "_mm_cvtsi128_si32(_mm_cvtepu8_epi32(_mm_set1_epi8((char)b)))",
    "_mm_cvtps_epi32/_mm_cvttps_epi32": "_mm_cvtsi128_si32(_mm_add_epi32(_mm_cvtps_epi32(_mm_set1_ps(2.5f)), _mm_cvttps_epi32(_mm_set1_ps(2.5f))))",
    "_mm_cvtsd_si32": "_mm_cvtsd_si32(_mm_set_sd(2.5))",
    "_mm_sqrt_ps/_mm_rsqrt_ps/_mm_rcp_ps": "(uint32_t)_mm_cvtss_f32(_mm_add_ps(_mm_sqrt_ps(_mm_set1_ps(4)), _mm_add_ps(_mm_rsqrt_ps(_mm_set1_ps(4)), _mm_rcp_ps(_mm_set1_ps(4)))))",
    "_mm_round_ps": "(uint32_t)_mm_cvtss_f32(_mm_round_ps(_mm_set1_ps(2.5f), _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC))",
    "_mm_hadd_ps": "(uint32_t)_mm_cvtss_f32(_mm_hadd_ps(_mm_set1_ps(1), _mm_set1_ps(2)))",
    "_mm_dp_ps": "(uint32_t)_mm_cvtss_f32(_mm_dp_ps(_mm_set1_ps(1), _mm_set1_ps(2), 0xff))",
    "_mm_testz_si128": "_mm_testz_si128(_mm_set1_epi32(b), _mm_set1_epi32(1))",
    "_mm_cmpistri": "_mm_cmpistri(_mm_set1_epi8((char)b), _mm_set1_epi8(3), _SIDD_CMP_EQUAL_ANY)",
    "_mm_loadu_si128": "_mm_cvtsi128_si32(_mm_loadu_si128((const __m128i *)p))",
    "_mm_storeu_si128": "(_mm_storeu_si128((__m128i *)q, _mm_set1_epi32(b)), 1)",
    "_mm_load_ss/_mm_store_ss": "(_mm_store_ss((float *)q, _mm_load_ss((const float *)p)), 1)",
    "_mm_loadl_epi64": "_mm_cvtsi128_si32(_mm_loadl_epi64((const __m128i *)p))",
    "_mm_stream_si32": "(_mm_stream_si32((int *)q, 1), 1)",
    "_mm_stream_ps": "(_mm_stream_ps((float *)q, _mm_set1_ps(1)), 1)",
    "_mm_aesenc_si128": "_mm_cvtsi128_si32(_mm_aesenc_si128(_mm_set1_epi32(b), _mm_set1_epi32(7)))",
    "_mm_aeskeygenassist_si128": "_mm_cvtsi128_si32(_mm_aeskeygenassist_si128(_mm_set1_epi32(b), 1))",
    "_mm_clmulepi64_si128": "_mm_cvtsi128_si32(_mm_clmulepi64_si128(_mm_set1_epi32(b), _mm_set1_epi32(7), 0))",
    "_mm_sha256rnds2_epu32": "_mm_cvtsi128_si32(_mm_sha256rnds2_epu32(_mm_set1_epi32(b), _mm_set1_epi32(3), _mm_set1_epi32(5)))",
    "_mm_crc32_u8": "_mm_crc32_u8(b, (unsigned char)a)",
    "_mm_crc32_u32": "_mm_crc32_u32(b, (uint32_t)a)",
    "_mm_popcnt_u32": "_mm_popcnt_u32(b)",
    "_mm_getcsr": "_mm_getcsr() != 0",
    "_mm_pause": "(_mm_pause(), 1)",
    "_mm_prefetch": "(_mm_prefetch((const char *)p, _MM_HINT_T0), 1)",
    "_mm_mfence/sfence/lfence": "(_mm_mfence(), _mm_sfence(), _mm_lfence(), 1)",
    "_mm_clflush": "(_mm_clflush(p), 1)",
    "_mm256_add_epi32/_mm256_extract_epi32": "_mm256_extract_epi32(_mm256_add_epi32(_mm256_set1_epi32(b), _mm256_set1_epi32(2)), 3)",
    "_mm256_movemask_epi8": "_mm256_movemask_epi8(_mm256_set1_epi8((char)b))",
    "_mm256_shuffle_epi8": "_mm256_extract_epi32(_mm256_shuffle_epi8(_mm256_set1_epi32(b), _mm256_setzero_si256()), 0)",
    "_mm256_permutevar8x32_epi32": "_mm256_extract_epi32(_mm256_permutevar8x32_epi32(_mm256_set1_epi32(b), _mm256_setzero_si256()), 0)",
    "_mm256_permute2x128_si256": "_mm256_extract_epi32(_mm256_permute2x128_si256(_mm256_set1_epi32(b), _mm256_set1_epi32(2), 0x21), 0)",
    "_mm256_permute4x64_epi64": "_mm256_extract_epi32(_mm256_permute4x64_epi64(_mm256_set1_epi32(b), 0x1b), 0)",
    "_mm256_unpacklo_epi16": "_mm256_extract_epi32(_mm256_unpacklo_epi16(_mm256_set1_epi16((short)b), _mm256_set1_epi16(2)), 0)",
    "_mm256_srli_epi64": "_mm256_extract_epi32(_mm256_srli_epi64(_mm256_set1_epi32(b), 7), 0)",
    "_mm256_sllv_epi32": "_mm256_extract_epi32(_mm256_sllv_epi32(_mm256_set1_epi32(b), _mm256_set1_epi32(3)), 0)",
    "_mm256_cvtepu8_epi16": "_mm256_extract_epi16(_mm256_cvtepu8_epi16(_mm_set1_epi8((char)b)), 0)",
    "_mm256_castsi256_si128/_mm256_extracti128_si256": "_mm_cvtsi128_si32(_mm_add_epi32(_mm256_castsi256_si128(_mm256_set1_epi32(b)), _mm256_extracti128_si256(_mm256_set1_epi32(b), 1)))",
    "_mm256_inserti128_si256": "_mm256_extract_epi32(_mm256_inserti128_si256(_mm256_setzero_si256(), _mm_set1_epi32(b), 1), 5)",
    "_mm256_broadcastsi128_si256": "_mm256_extract_epi32(_mm256_broadcastsi128_si256(_mm_set1_epi32(b)), 5)",
    "_mm256_blendv_epi8": "_mm256_extract_epi32(_mm256_blendv_epi8(_mm256_set1_epi8(1), _mm256_set1_epi8(2), _mm256_set1_epi8((char)b)), 0)",
    "_mm256_madd_epi16": "_mm256_extract_epi32(_mm256_madd_epi16(_mm256_set1_epi16((short)b), _mm256_set1_epi16(3)), 0)",
    "_mm256_mul_epu32": "_mm256_extract_epi32(_mm256_mul_epu32(_mm256_set1_epi32(b), _mm256_set1_epi32(3)), 0)",
    "_mm256_cmpgt_epi32": "_mm256_movemask_epi8(_mm256_cmpgt_epi32(_mm256_set1_epi32(b), _mm256_set1_epi32(3)))",
    "_mm256_fmadd_ps": "(uint32_t)_mm256_cvtss_f32(_mm256_fmadd_ps(_mm256_set1_ps(2), _mm256_set1_ps(3), _mm256_set1_ps(1)))",
    "_mm256_cmp_ps": "_mm256_movemask_ps(_mm256_cmp_ps(_mm256_set1_ps(1), _mm256_set1_ps(2), _CMP_LT_OQ))",
    "_mm256_hadd_ps": "(uint32_t)_mm256_cvtss_f32(_mm256_hadd_ps(_mm256_set1_ps(1), _mm256_set1_ps(2)))",
    "_mm256_cvtps_ph": "_mm_extract_epi16(_mm256_cvtps_ph(_mm256_set1_ps(1.5f), 0), 0)",
    "_mm_cvtph_ps": "(uint32_t)_mm_cvtss_f32(_mm_cvtph_ps(_mm_set1_epi16(0x3c00)))",
    "_mm256_loadu_si256/_mm256_storeu_si256": "(_mm256_storeu_si256((__m256i *)q, _mm256_loadu_si256((const __m256i *)p)), 1)",
    "_mm256_maskload_epi32": "_mm256_extract_epi32(_mm256_maskload_epi32((const int *)p, _mm256_set1_epi32(-1)), 0)",
    "_mm256_i32gather_epi32": "_mm256_extract_epi32(_mm256_i32gather_epi32((const int *)p, _mm256_setzero_si256(), 4), 0)",
    "_mm256_testz_si256": "_mm256_testz_si256(_mm256_set1_epi32(b), _mm256_set1_epi32(1))",
    "_mm256_zeroupper": "(_mm256_zeroupper(), 1)",
    "_mm512_add_epi32/_mm512_reduce_add_epi32": "_mm512_reduce_add_epi32(_mm512_add_epi32(_mm512_set1_epi32(b), _mm512_set1_epi32(1)))",
    "_mm512_cmpeq_epi8_mask": "(uint32_t)_mm512_cmpeq_epi8_mask(_mm512_set1_epi8((char)b), _mm512_setzero_si512())",
    "_mm512_mask_blend_epi32": "_mm512_reduce_add_epi32(_mm512_mask_blend_epi32(0x00ff, _mm512_set1_epi32(1), _mm512_set1_epi32(b)))",
    "_mm512_maskz_loadu_epi32": "_mm512_reduce_add_epi32(_mm512_maskz_loadu_epi32(0x000f, p))",
    "_mm512_permutexvar_epi32": "_mm512_reduce_add_epi32(_mm512_permutexvar_epi32(_mm512_setzero_si512(), _mm512_set1_epi32(b)))",
    "_mm512_ternarylogic_epi32": "_mm512_reduce_add_epi32(_mm512_ternarylogic_epi32(_mm512_set1_epi32(b), _mm512_set1_epi32(3), _mm512_set1_epi32(5), 0x96))",
    "_mm512_kortestz": "_mm512_kortestz(0, (__mmask16)b)",
    "_mm512_cvtepi32_epi8": "_mm_cvtsi128_si32(_mm512_cvtepi32_epi8(_mm512_set1_epi32(b)))",
    "_mm512_mask_compressstoreu_epi32": "(_mm512_mask_compressstoreu_epi32(q, 0x00ff, _mm512_set1_epi32(b)), 1)",
}

BITS_COMMON = {
    "_lzcnt_u32": "_lzcnt_u32(b | 1)",
    "_tzcnt_u32": "_tzcnt_u32(b | 1)",
    "_pdep_u32/_pext_u32": "_pdep_u32(b, 0xff00ff) ^ _pext_u32(b, 0xff00ff)",
    "_andn/_blsr/_bextr/_bzhi": "_andn_u32(b, 0xf0f0) ^ _blsr_u32(b) ^ _bextr_u32(b, 4, 8) ^ _bzhi_u32(b, 7)",
    "_rdtsc": "__rdtsc() != 0",
    "_rotl/_rotr": "_rotl(b, 3) ^ _rotr(b, 5)",
    "_lzcnt_u64": "_lzcnt_u64(a | 1)",
    "_tzcnt_u64": "_tzcnt_u64(a | 1)",
    "_mm_crc32_u64": "_mm_crc32_u64(b, a)",
    "_mm_cvtsi128_si64": "_mm_cvtsi128_si64(_mm_set1_epi32(b))",
    "_mm_cvtsi64_si128": "_mm_cvtsi128_si32(_mm_cvtsi64_si128(a))",
    "_pdep_u64": "_pdep_u64(a, 0xff00ff00ff00ffull)",
    "_xgetbv": "(_xgetbv(0) & 6) != 0",
    "_mm_setcsr": "(_mm_setcsr(_mm_getcsr()), 1)",
}

GNU_X86 = {
    "__get_cpuid": "({ unsigned e, bb, c, d; __get_cpuid(1, &e, &bb, &c, &d) ? c : 0; })",
    "__cpuid_count": "({ unsigned e, bb, c, d; __cpuid_count(7, 0, e, bb, c, d); bb; })",
    "__get_cpuid_max": "__get_cpuid_max(0, 0)",
    "__rdtscp": "({ unsigned aux; __rdtscp(&aux) != 0; })",
    "_popcnt32": "_popcnt32(b)",
    "_bit_scan_forward": "_bit_scan_forward(b | 1)",
    "_bit_scan_reverse": "_bit_scan_reverse(b | 1)",
    "__bsrd": "__bsrd(b | 1)",
    "_bswap": "_bswap(b)",
    "_bswap64": "_bswap64(a)",
    "__crc32b": "__crc32b(b, (unsigned char)a)",
    "_mulx_u32": "({ unsigned hi; _mulx_u32(b, b, &hi) ^ hi; })",
    "_mulx_u64": "({ unsigned long long hi; _mulx_u64(a, a, &hi) ^ hi; })",
    "_addcarry_u32": "({ unsigned out; _addcarry_u32(1, b, b, &out) + out; })",
    "_addcarry_u64": "({ unsigned long long out; _addcarry_u64(1, a, a, &out) + out; })",
    "_rdrand32_step": "({ unsigned r; _rdrand32_step(&r) >= 0; })",
    "_rdseed32_step": "({ unsigned r; _rdseed32_step(&r) >= 0; })",
    "_cvtsh_ss": "(uint32_t)_cvtsh_ss((unsigned short)b)",
    "_xbegin": "_xbegin() != 0",
    "__readeflags": "__readeflags() != 0",
    "_mm_malloc/_mm_free": "({ void *m = _mm_malloc(64, 64); _mm_free(m); 1; })",
    "_mm_cvtsi32_si128+_mm_cvtsi128_si32": "_mm_cvtsi128_si32(_mm_cvtsi32_si128(b))",
}

MSVC_ONLY = {
    "_BitScanForward": "_BitScanForward(&index, b | 1) + index",
    "_BitScanReverse": "_BitScanReverse(&index, b | 1) + index",
    "_BitScanForward64": "_BitScanForward64(&index, a | 1) + index",
    "__popcnt": "__popcnt(b)",
    "__popcnt64": "__popcnt64(a)",
    "__lzcnt": "__lzcnt(b)",
    "_byteswap_ulong": "_byteswap_ulong(b)",
    "_byteswap_uint64": "_byteswap_uint64(a)",
    "_rotl8/_rotl64": "_rotl8((unsigned char)b, 3) ^ _rotl64(a, 5)",
    "__cpuid": "(__cpuid(regs, 0), regs[0])",
    "__cpuidex": "(__cpuidex(regs, 7, 0), regs[1])",
    "_InterlockedIncrement": "_InterlockedIncrement((volatile long *)q)",
    "_InterlockedCompareExchange": "_InterlockedCompareExchange((volatile long *)q, 1, 0)",
    "_InterlockedExchangeAdd64": "_InterlockedExchangeAdd64((volatile long long *)q, 1)",
    "_ReadWriteBarrier": "(_ReadWriteBarrier(), 1)",
    "__umulh/_umul128": "__umulh(a, a) ^ _umul128(a, a, &high) ^ high",
    "__shiftleft128": "__shiftleft128(a, a, 3)",
    "_addcarry_u32": "_addcarry_u32(1, b, b, &out32) + out32",
    "__readgsqword": "__readgsqword(0x30) != 0",
    "__debugbreak": "b == 12345 ? (__debugbreak(), 0) : 1",
    "__fastfail": "b == 12345 ? (__fastfail(7), 0) : 1",
    "_mm_pause": "(_mm_pause(), 1)",
    "__rdtscp": "__rdtscp(&aux) != 0",
    "_mul128": "_mul128((long long)a, 3, (long long *)&high) ^ high",
    "__stosb": "(__stosb((unsigned char *)q, 0, 4), 1)",
}

ARM_PROBES = {
    "__clz": "__clz(b | 1)",
    "__clzll": "__clzll(a | 1)",
    "__cls": "__cls(b)",
    "__rbit": "__rbit(b)",
    "__rbitll": "__rbitll(a)",
    "__rev": "__rev(b)",
    "__revll": "__revll(a)",
    "__rev16": "__rev16(b)",
    "__revsh": "__revsh((int16_t)b)",
    "__ror": "__ror(b, 3)",
    "__dmb/__dsb/__isb": "(__dmb(0xf), __dsb(0xf), __isb(0xf), 1)",
    "__yield": "(__yield(), 1)",
    "__wfe/__sev": "b == 12345 ? (__wfe(), __sev(), 0) : 1",
    "__nop": "(__nop(), 1)",
    "__crc32b": "__crc32b(b, (uint8_t)a)",
    "__crc32w": "__crc32w(b, (uint32_t)a)",
    "__crc32d": "__crc32d(b, a)",
    "__crc32cd": "__crc32cd(b, a)",
    "__qadd/__qsub": "__qadd((int32_t)b, (int32_t)b) ^ __qsub((int32_t)b, 3)",
    "__ssat/__usat": "__ssat((int32_t)b, 8) ^ __usat((int32_t)b, 8)",
    "__smulbb": "__smulbb((int32_t)b, (int32_t)b)",
    "__smlabb": "__smlabb((int32_t)b, (int32_t)b, 3)",
    "__uadd8/__usad8": "__uadd8(b, b) ^ __usad8(b, 3)",
    "__arm_rsr64": "__arm_rsr64(\"cntvct_el0\") != 0",
    "__arm_rsr": "__arm_rsr(\"cntvct_el0\") != 0",
    "__pld": "(__pld(p), 1)",
    "__builtin_prefetch": "(__builtin_prefetch(p, 0, 3), 1)",
    "vld1q_u8/vst1q_u8": "(vst1q_u8((uint8_t *)q, vld1q_u8((const uint8_t *)p)), 1)",
    "vld1q_u32": "vgetq_lane_u32(vld1q_u32((const uint32_t *)p), 1)",
    "vld1q_dup_u32": "vgetq_lane_u32(vld1q_dup_u32((const uint32_t *)p), 1)",
    "vld1q_lane_u32": "vgetq_lane_u32(vld1q_lane_u32((const uint32_t *)p, vdupq_n_u32(b), 2), 2)",
    "vst1q_lane_u32": "(vst1q_lane_u32((uint32_t *)q, vdupq_n_u32(b), 1), 1)",
    "vld2q_u8": "vgetq_lane_u8(vld2q_u8((const uint8_t *)p).val[1], 1)",
    "vld3q_u8": "vgetq_lane_u8(vld3q_u8((const uint8_t *)p).val[2], 1)",
    "vst4q_u8": "({ uint8x16x4_t v = {{vdupq_n_u8(1), vdupq_n_u8(2), vdupq_n_u8(3), vdupq_n_u8(4)}}; vst4q_u8((uint8_t *)q, v); 1; })",
    "vld1q_u8_x4": "vgetq_lane_u8(vld1q_u8_x4((const uint8_t *)p).val[3], 0)",
    "vget_low/high+vcombine": "vgetq_lane_u32(vcombine_u32(vget_high_u32(vdupq_n_u32(b)), vget_low_u32(vdupq_n_u32(3))), 0)",
    "vcreate_u64/vset_lane": "vget_lane_u64(vset_lane_u64(a, vcreate_u64(7), 0), 0)",
    "vmovl_u8/vmovn_u16": "vget_lane_u8(vmovn_u16(vmovl_u8(vdup_n_u8((uint8_t)b))), 0)",
    "vqmovn_s32/vqmovun_s16": "vget_lane_u8(vqmovun_s16(vcombine_s16(vqmovn_s32(vdupq_n_s32((int32_t)b)), vdup_n_s16(1))), 0)",
    "vaddl_u8/vaddw_u8": "vgetq_lane_u16(vaddw_u8(vaddl_u8(vdup_n_u8(1), vdup_n_u8((uint8_t)b)), vdup_n_u8(2)), 0)",
    "vmull_u8/vmlal_u16": "vgetq_lane_u32(vmlal_u16(vdupq_n_u32(1), vdup_n_u16((uint16_t)b), vdup_n_u16(3)), 0) ^ vgetq_lane_u16(vmull_u8(vdup_n_u8(2), vdup_n_u8(3)), 0)",
    "vmull_p8": "vgetq_lane_p16(vmull_p8(vdup_n_p8((poly8_t)b), vdup_n_p8(3)), 0)",
    "vmull_p64": "(uint64_t)vmull_p64(a, 7)",
    "vpadd_u8/vpaddlq_u8": "vget_lane_u8(vpadd_u8(vdup_n_u8((uint8_t)b), vdup_n_u8(3)), 0) ^ vgetq_lane_u16(vpaddlq_u8(vdupq_n_u8(2)), 0)",
    "vpmax_u8/vpmin_u8": "vget_lane_u8(vpmax_u8(vpmin_u8(vdup_n_u8((uint8_t)b), vdup_n_u8(9)), vdup_n_u8(3)), 0)",
    "vabdq_u8/vabaq_u8": "vgetq_lane_u8(vabaq_u8(vdupq_n_u8(1), vabdq_u8(vdupq_n_u8((uint8_t)b), vdupq_n_u8(3)), vdupq_n_u8(5)), 0)",
    "vabsq_s16/vnegq_s32": "vgetq_lane_s16(vabsq_s16(vdupq_n_s16((int16_t)b)), 0) ^ vgetq_lane_s32(vnegq_s32(vdupq_n_s32(3)), 0)",
    "vhaddq_u8/vrhaddq_u8": "vgetq_lane_u8(vrhaddq_u8(vhaddq_u8(vdupq_n_u8((uint8_t)b), vdupq_n_u8(3)), vdupq_n_u8(5)), 0)",
    "vqaddq_u8/vqsubq_s16": "vgetq_lane_u8(vqaddq_u8(vdupq_n_u8((uint8_t)b), vdupq_n_u8(250)), 0) ^ vgetq_lane_s16(vqsubq_s16(vdupq_n_s16(1), vdupq_n_s16(2)), 0)",
    "vmulq_n_u32/vmlaq_u32": "vgetq_lane_u32(vmlaq_u32(vmulq_n_u32(vdupq_n_u32(b), 3), vdupq_n_u32(2), vdupq_n_u32(5)), 0)",
    "vqdmulhq_s16/vqrdmulhq_s16": "vgetq_lane_s16(vqrdmulhq_s16(vqdmulhq_s16(vdupq_n_s16((int16_t)b), vdupq_n_s16(3)), vdupq_n_s16(5)), 0)",
    "vmaxq_f32/vminq_u8": "(uint32_t)vgetq_lane_f32(vmaxq_f32(vdupq_n_f32(1), vdupq_n_f32(2)), 0) ^ vgetq_lane_u8(vminq_u8(vdupq_n_u8((uint8_t)b), vdupq_n_u8(3)), 0)",
    "vceqq_u8/vcgtq_s32/vtstq_u32": "vgetq_lane_u8(vceqq_u8(vdupq_n_u8((uint8_t)b), vdupq_n_u8(3)), 0) ^ vgetq_lane_u32(vcgtq_s32(vdupq_n_s32(1), vdupq_n_s32(2)), 0) ^ vgetq_lane_u32(vtstq_u32(vdupq_n_u32(b), vdupq_n_u32(1)), 0)",
    "vandq/vorrq/veorq/vbicq/vmvnq": "vgetq_lane_u8(vmvnq_u8(vbicq_u8(veorq_u8(vorrq_u8(vandq_u8(vdupq_n_u8((uint8_t)b), vdupq_n_u8(3)), vdupq_n_u8(4)), vdupq_n_u8(5)), vdupq_n_u8(6))), 0)",
    "vbslq_u8": "vgetq_lane_u8(vbslq_u8(vdupq_n_u8(0xf0), vdupq_n_u8(1), vdupq_n_u8((uint8_t)b)), 0)",
    "vshlq_u32/vshlq_n_u32": "vgetq_lane_u32(vshlq_u32(vshlq_n_u32(vdupq_n_u32(b), 3), vdupq_n_s32(-1)), 0)",
    "vshrq_n_u32/vrshrq_n_s16": "vgetq_lane_u32(vshrq_n_u32(vdupq_n_u32(b), 3), 0) ^ vgetq_lane_s16(vrshrq_n_s16(vdupq_n_s16(9), 2), 0)",
    "vsraq_n_u32/vsliq_n_u32": "vgetq_lane_u32(vsliq_n_u32(vsraq_n_u32(vdupq_n_u32(1), vdupq_n_u32(b), 3), vdupq_n_u32(1), 4), 0)",
    "vshrn_n_u16/vqrshrun_n_s16": "vget_lane_u8(vshrn_n_u16(vdupq_n_u16((uint16_t)b), 4), 0) ^ vget_lane_u8(vqrshrun_n_s16(vdupq_n_s16(300), 2), 0)",
    "vqshlq_n_u8": "vgetq_lane_u8(vqshlq_n_u8(vdupq_n_u8((uint8_t)b), 3), 0)",
    "vrev64q_u8/vrev32q_u16": "vgetq_lane_u8(vrev64q_u8(vdupq_n_u8((uint8_t)b)), 0) ^ vgetq_lane_u16(vrev32q_u16(vdupq_n_u16(3)), 0)",
    "vextq_u8": "vgetq_lane_u8(vextq_u8(vdupq_n_u8(1), vdupq_n_u8(2), 3), 15)",
    "vzipq_u8": "vgetq_lane_u8(vzipq_u8(vdupq_n_u8(1), vdupq_n_u8(2)).val[0], 1)",
    "vuzpq_u16/vtrnq_u32": "vgetq_lane_u16(vuzpq_u16(vdupq_n_u16(1), vdupq_n_u16(2)).val[1], 0) ^ vgetq_lane_u32(vtrnq_u32(vdupq_n_u32(1), vdupq_n_u32(b)).val[0], 1)",
    "vtbl1_u8": "vget_lane_u8(vtbl1_u8(vdup_n_u8((uint8_t)b), vdup_n_u8(1)), 0)",
    "vtbl2_u8": "({ uint8x8x2_t t = {{vdup_n_u8(1), vdup_n_u8((uint8_t)b)}}; vget_lane_u8(vtbl2_u8(t, vdup_n_u8(9)), 0); })",
    "vqtbl1q_u8": "vgetq_lane_u8(vqtbl1q_u8(vdupq_n_u8((uint8_t)b), vdupq_n_u8(1)), 0)",
    "vqtbl2q_u8": "({ uint8x16x2_t t = {{vdupq_n_u8(1), vdupq_n_u8((uint8_t)b)}}; vgetq_lane_u8(vqtbl2q_u8(t, vdupq_n_u8(17)), 0); })",
    "vcntq_u8": "vgetq_lane_u8(vcntq_u8(vdupq_n_u8((uint8_t)b)), 0)",
    "vclzq_u32/vclsq_s32": "vgetq_lane_u32(vclzq_u32(vdupq_n_u32(b)), 0) ^ vgetq_lane_s32(vclsq_s32(vdupq_n_s32(3)), 0)",
    "vreinterpretq_u64_u8": "vgetq_lane_u64(vreinterpretq_u64_u8(vdupq_n_u8((uint8_t)b)), 0)",
    "vcvtq_s32_f32/vcvtq_f32_u32": "vgetq_lane_s32(vcvtq_s32_f32(vcvtq_f32_u32(vdupq_n_u32(b))), 0)",
    "vcvtq_n_f32_s32": "(uint32_t)vgetq_lane_f32(vcvtq_n_f32_s32(vdupq_n_s32((int32_t)b), 4), 0)",
    "vcvt_f16_f32/vcvt_f32_f16": "(uint32_t)vgetq_lane_f32(vcvt_f32_f16(vcvt_f16_f32(vdupq_n_f32(1.5f))), 0)",
    "vrecpeq_f32/vrsqrteq_f32": "(uint32_t)vgetq_lane_f32(vrecpsq_f32(vrecpeq_f32(vdupq_n_f32(4)), vrsqrteq_f32(vdupq_n_f32(4))), 0)",
    "vfmaq_f32": "(uint32_t)vgetq_lane_f32(vfmaq_f32(vdupq_n_f32(1), vdupq_n_f32(2), vdupq_n_f32(3)), 0)",
    "vmlaq_lane_f32": "(uint32_t)vgetq_lane_f32(vmlaq_lane_f32(vdupq_n_f32(1), vdupq_n_f32(2), vdup_n_f32(3), 1), 0)",
    "vrndnq_f32": "(uint32_t)vgetq_lane_f32(vrndnq_f32(vdupq_n_f32(2.5f)), 0)",
    "vsqrtq_f32/vdivq_f32": "(uint32_t)vgetq_lane_f32(vdivq_f32(vsqrtq_f32(vdupq_n_f32(4)), vdupq_n_f32(2)), 0)",
    "vaddvq_u8/vmaxvq_u8/vaddlvq_u8": "vaddvq_u8(vdupq_n_u8((uint8_t)b)) ^ vmaxvq_u8(vdupq_n_u8(3)) ^ vaddlvq_u8(vdupq_n_u8(5))",
    "vzip1q_u8/vuzp2q_u8/vtrn1q_u8": "vgetq_lane_u8(vtrn1q_u8(vuzp2q_u8(vzip1q_u8(vdupq_n_u8(1), vdupq_n_u8((uint8_t)b)), vdupq_n_u8(3)), vdupq_n_u8(5)), 0)",
    "vpaddq_u32": "vgetq_lane_u32(vpaddq_u32(vdupq_n_u32(b), vdupq_n_u32(3)), 0)",
    "vcvtnq_s32_f32": "vgetq_lane_s32(vcvtnq_s32_f32(vdupq_n_f32(2.5f)), 0)",
    "vmull_high_u8": "vgetq_lane_u16(vmull_high_u8(vdupq_n_u8((uint8_t)b), vdupq_n_u8(3)), 0)",
    "vfmaq_laneq_f32": "(uint32_t)vgetq_lane_f32(vfmaq_laneq_f32(vdupq_n_f32(1), vdupq_n_f32(2), vdupq_n_f32(3), 2), 0)",
    "vaeseq_u8/vaesmcq_u8": "vgetq_lane_u8(vaesmcq_u8(vaeseq_u8(vdupq_n_u8((uint8_t)b), vdupq_n_u8(7))), 0)",
    "vsha256hq_u32": "vgetq_lane_u32(vsha256hq_u32(vdupq_n_u32(b), vdupq_n_u32(3), vdupq_n_u32(5)), 0)",
    "vsha1cq_u32": "vgetq_lane_u32(vsha1cq_u32(vdupq_n_u32(b), b, vdupq_n_u32(5)), 0)",
    "vdotq_u32": "vgetq_lane_u32(vdotq_u32(vdupq_n_u32(0), vdupq_n_u8(2), vdupq_n_u8(3)), 0)",
    "vdotq_lane_s32": "vgetq_lane_s32(vdotq_lane_s32(vdupq_n_s32(0), vdupq_n_s8(2), vdup_n_s8(3), 1), 0)",
}

PROBES = {
    "x86": {**SSE_COMMON, **BITS_COMMON, **GNU_X86},
    "msvc": {**SSE_COMMON, **BITS_COMMON, **MSVC_ONLY},
    "arm": ARM_PROBES,
}

PRELUDE = {
    "x86": "",
    "msvc": "  unsigned long index = 0; int regs[4] = {0}; unsigned long long high = 0;\n"
    "  unsigned out32 = 0; unsigned aux = 0;\n"
    "  (void)index; (void)regs; (void)high; (void)out32; (void)aux;\n",
    "arm": "",
}


def probe_source(family, expr):
    includes = "".join(f"#include <{header}>\n" for header in HEADERS[family])
    return (
        includes
        + "uint64_t probe(uint64_t a, uint32_t b, const void *p, void *q) {\n"
        + PRELUDE[family]
        + "  (void)a; (void)b; (void)p; (void)q;\n"
        + f"  return (uint64_t)({expr});\n"
        + "}\n"
    )


def oracle_accepts(oracle, flags, path):
    if oracle[0] == "msvc":
        environment = {**os.environ, "MSVC_ARCH": oracle[1]}
        result = subprocess.run(
            [str(CL), "/nologo", "/Zs", *flags, path.name],
            cwd=path.parent,
            capture_output=True,
            text=True,
            env=environment,
        )
        return result.returncode == 0
    result = subprocess.run(
        [*oracle, *flags, "-ffreestanding", "-fsyntax-only", "-w", str(path)],
        capture_output=True,
        text=True,
    )
    return result.returncode == 0


def reason(output):
    for line in output.splitlines():
        match = re.search(r"help: (.*)", line)
        if match:
            return match[1].strip()[:200]
    for line in output.splitlines():
        match = re.match(r"\s*×\s+(.*)", line)
        if match and not re.search(r"semantic analysis failed|to slate-parser IR", match[1]):
            return match[1].strip()[:200]
    for line in output.splitlines():
        if line.strip():
            return line.strip()[:200]
    return "?"


def run(job):
    slate, directory, index, config, name, expr = job
    family, target, flavor, oracle, flags = config
    path = directory / f"p{index}.c"
    path.write_text(probe_source(family, expr))
    if not oracle_accepts(oracle, flags, path):
        return {"status": "n/a", "name": name}
    result = subprocess.run(
        [slate, "translate", f"--target={target}", f"--flavor={flavor}", *flags, str(path)],
        capture_output=True,
        text=True,
    )
    if result.returncode == 0:
        return {"status": "ok", "name": name}
    return {
        "status": "fail",
        "name": name,
        "reason": reason(result.stdout + result.stderr),
        "probe": str(path),
    }


def label(config):
    family, target, flavor, _, flags = config
    return f"{target} {flavor} {flags[0]}"


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--only", action="append", default=[], help="run configurations whose label contains this text (repeatable)")
    parser.add_argument("--jobs", type=int, default=os.cpu_count() or 8)
    parser.add_argument("--slate", default=str(ROOT / "target/test-cache/release/slate"))
    parser.add_argument("--json", help="write every result to this file")
    parser.add_argument("--keep", help="write probes to this directory and keep them")
    args = parser.parse_args()

    configs = [config for config in CONFIGS if not args.only or any(text in label(config) for text in args.only)]
    missing = sorted({config[3][0] for config in configs if config[3][0] != "msvc" and not shutil.which(config[3][0])})
    if any(config[3][0] == "msvc" for config in configs) and not os.access(CL, os.X_OK):
        missing.append(str(CL))
    if missing:
        print(f"skipping configurations whose oracle is missing: {', '.join(missing)}")
        configs = [
            config
            for config in configs
            if (config[3][0] == "msvc" and os.access(CL, os.X_OK)) or shutil.which(config[3][0])
        ]

    base = pathlib.Path(args.keep) if args.keep else pathlib.Path(tempfile.mkdtemp(prefix="intrinsic_sweep_"))
    jobs = []
    for number, config in enumerate(configs):
        directory = base / f"{number:02}-{label(config).replace(' ', '_').replace('=', '')}"
        directory.mkdir(parents=True, exist_ok=True)
        for index, (name, expr) in enumerate(PROBES[config[0]].items()):
            jobs.append((args.slate, directory, index, config, name, expr))
    with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
        results = list(pool.map(run, jobs))

    report = collections.defaultdict(list)
    for job, result in zip(jobs, results):
        report[label(job[3])].append(result)
    for name, entries in report.items():
        counts = collections.Counter(entry["status"] for entry in entries)
        print(f"=== {name}: ok {counts['ok']}, fail {counts['fail']}, n/a {counts['n/a']}")
        for entry in entries:
            if entry["status"] == "fail":
                print(f"    {entry['name']}: {entry['reason']}")
    if args.json:
        pathlib.Path(args.json).write_text(json.dumps(report, indent=2) + "\n")
    if not args.keep:
        shutil.rmtree(base)


if __name__ == "__main__":
    main()
