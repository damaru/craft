// source: refs/rust/src/llvm-project/clang/test/Sema/builtins-x86.c
// tags: sema x86
// review: ok
// c-note: upstream is -fsyntax-only -verify on x86_64 darwin: every call is
// an expected error (32-bit-only eflags builtins, immediate[0/31] for
// cmpps/cmppd/cmpss/cmpsd and cmpps512/cmppd512 masks, [0/7] for vpcomu*,
// invalid rounding for getmant/mask-rounding, scale 5 for gatherd_d,
// [0/255] for vpshld*/vpshrd* 512/256/128 forms, non-constant flags for
// lwpins/lwpval 32/64). An ok_ test must check clean, so all __m128/__m256/
// __m512 vector types and __mmask8/16/32 flatten to i32, each distinct
// builtin becomes an i32 stub fn, out-of-range immediates become the low
// end of their range (0), invalid rounding 10 becomes valid 4, gather scale
// 5 becomes 2, and the valid rounding lines (4/8/12 no-error) are kept.
// The (void*)free / (__mmask16)-1 casts become plain i32 0 / -1 (name them:
// x as c_* / cast to ptr do not lower). main is added for run mode.
fn __builtin_ia32_readeflags_u32() -> i32 { return 0; }
fn __builtin_ia32_writeeflags_u32(v: i32) -> i32 { return v; }
fn __builtin_ia32_cmpps(a: i32, b: i32, c: i32) -> i32 { return a + b + c; }
fn __builtin_ia32_cmppd(a: i32, b: i32, c: i32) -> i32 { return a + b + c; }
fn __builtin_ia32_cmpss(a: i32, b: i32, c: i32) -> i32 { return a + b + c; }
fn __builtin_ia32_cmpsd(a: i32, b: i32, c: i32) -> i32 { return a + b + c; }
fn __builtin_ia32_cmpps512_mask(a: i32, b: i32, c: i32, d: i32, e: i32) -> i32 { return a + b + c + d + e; }
fn __builtin_ia32_cmppd512_mask(a: i32, b: i32, c: i32, d: i32, e: i32) -> i32 { return a + b + c + d + e; }
fn __builtin_ia32_vpcomub(a: i32, b: i32, c: i32) -> i32 { return a + b + c; }
fn __builtin_ia32_vpcomuw(a: i32, b: i32, c: i32) -> i32 { return a + b + c; }
fn __builtin_ia32_vpcomud(a: i32, b: i32, c: i32) -> i32 { return a + b + c; }
fn __builtin_ia32_vpcomuq(a: i32, b: i32, c: i32) -> i32 { return a + b + c; }
fn __builtin_ia32_getmantps512_mask(a: i32, b: i32, c: i32, d: i32, e: i32) -> i32 { return a + b + c + d + e; }
fn __builtin_ia32_getmantss_round_mask(a: i32, b: i32, c: i32, d: i32, e: i32, f: i32) -> i32 { return a + b + c + d + e + f; }
fn __builtin_ia32_gatherd_d(a: i32, b: i32, c: i32, d: i32, e: i32) -> i32 { return a + b + c + d + e; }
fn __builtin_ia32_vpshldq512(a: i32, b: i32, c: i32) -> i32 { return a + b + c; }
fn __builtin_ia32_vpshldd512(a: i32, b: i32, c: i32) -> i32 { return a + b + c; }
fn __builtin_ia32_vpshldw512(a: i32, b: i32, c: i32) -> i32 { return a + b + c; }
fn __builtin_ia32_vpshrdq512(a: i32, b: i32, c: i32) -> i32 { return a + b + c; }
fn __builtin_ia32_vpshrdd512(a: i32, b: i32, c: i32) -> i32 { return a + b + c; }
fn __builtin_ia32_vpshrdw512(a: i32, b: i32, c: i32) -> i32 { return a + b + c; }
fn __builtin_ia32_vpshldq256(a: i32, b: i32, c: i32) -> i32 { return a + b + c; }
fn __builtin_ia32_vpshldq128(a: i32, b: i32, c: i32) -> i32 { return a + b + c; }
fn __builtin_ia32_vpshldd256(a: i32, b: i32, c: i32) -> i32 { return a + b + c; }
fn __builtin_ia32_vpshldd128(a: i32, b: i32, c: i32) -> i32 { return a + b + c; }
fn __builtin_ia32_vpshldw256(a: i32, b: i32, c: i32) -> i32 { return a + b + c; }
fn __builtin_ia32_vpshldw128(a: i32, b: i32, c: i32) -> i32 { return a + b + c; }
fn __builtin_ia32_vpshrdq256(a: i32, b: i32, c: i32) -> i32 { return a + b + c; }
fn __builtin_ia32_vpshrdq128(a: i32, b: i32, c: i32) -> i32 { return a + b + c; }
fn __builtin_ia32_vpshrdd256(a: i32, b: i32, c: i32) -> i32 { return a + b + c; }
fn __builtin_ia32_vpshrdd128(a: i32, b: i32, c: i32) -> i32 { return a + b + c; }
fn __builtin_ia32_vpshrdw256(a: i32, b: i32, c: i32) -> i32 { return a + b + c; }
fn __builtin_ia32_vpshrdw128(a: i32, b: i32, c: i32) -> i32 { return a + b + c; }
fn __builtin_ia32_lwpins32(a: i32, b: i32, c: i32) -> i32 { return a + b + c; }
fn __builtin_ia32_lwpval32(a: i32, b: i32, c: i32) -> i32 { return a + b + c; }
fn __builtin_ia32_lwpins64(a: i32, b: i32, c: i32) -> i32 { return a + b + c; }
fn __builtin_ia32_lwpval64(a: i32, b: i32, c: i32) -> i32 { return a + b + c; }
fn call_x86_32_builtins() -> i32 {
    __builtin_ia32_readeflags_u32();
    __builtin_ia32_writeeflags_u32(4);
    return 0;
}
fn test__builtin_ia32_cmpps(a: i32, b: i32) -> i32 { return __builtin_ia32_cmpps(a, b, 0); }
fn test__builtin_ia32_cmppd(a: i32, b: i32) -> i32 { return __builtin_ia32_cmppd(a, b, 0); }
fn test__builtin_ia32_cmpss(a: i32, b: i32) -> i32 { return __builtin_ia32_cmpss(a, b, 0); }
fn test__builtin_ia32_cmpsd(a: i32, b: i32) -> i32 { return __builtin_ia32_cmpsd(a, b, 0); }
fn test__builtin_ia32_cmpps512_mask(a: i32, b: i32) -> i32 { return __builtin_ia32_cmpps512_mask(a, b, 0, -1, 4); }
fn test__builtin_ia32_cmppd512_mask(a: i32, b: i32) -> i32 { return __builtin_ia32_cmppd512_mask(a, b, 0, -1, 4); }
fn test__builtin_ia32_vpcomub(a: i32, b: i32) -> i32 { return __builtin_ia32_vpcomub(a, b, 0); }
fn test__builtin_ia32_vpcomuw(a: i32, b: i32) -> i32 { return __builtin_ia32_vpcomuw(a, b, 0); }
fn test__builtin_ia32_vpcomud(a: i32, b: i32) -> i32 { return __builtin_ia32_vpcomud(a, b, 0); }
fn test__builtin_ia32_vpcomuq(a: i32, b: i32) -> i32 { return __builtin_ia32_vpcomuq(a, b, 0); }
fn test__builtin_ia32_vpcomb(a: i32, b: i32) -> i32 { return __builtin_ia32_vpcomub(a, b, 0); }
fn test__builtin_ia32_vpcomw(a: i32, b: i32) -> i32 { return __builtin_ia32_vpcomuw(a, b, 0); }
fn test__builtin_ia32_vpcomd(a: i32, b: i32) -> i32 { return __builtin_ia32_vpcomud(a, b, 0); }
fn test__builtin_ia32_vpcomq(a: i32, b: i32) -> i32 { return __builtin_ia32_vpcomuq(a, b, 0); }
fn test__builtin_ia32_cmpps512_mask_rounding(a: i32, b: i32, u: i32) -> i32 { return __builtin_ia32_cmpps512_mask(a, b, 0, u, 4); }
fn test__builtin_ia32_cmpps512_mask_rounding_cur_dir(a: i32, b: i32, u: i32) -> i32 { return __builtin_ia32_cmpps512_mask(a, b, 0, u, 4); }
fn test__builtin_ia32_cmpps512_mask_rounding_sae1(a: i32, b: i32, u: i32) -> i32 { return __builtin_ia32_cmpps512_mask(a, b, 0, u, 8); }
fn test__builtin_ia32_cmpps512_mask_rounding_sae2(a: i32, b: i32, u: i32) -> i32 { return __builtin_ia32_cmpps512_mask(a, b, 0, u, 12); }
fn test__builtin_ia32_getmantps512_mask(a: i32, b: i32) -> i32 { return __builtin_ia32_getmantps512_mask(a, 0, b, -1, 4); }
fn test__builtin_ia32_getmantss_round_mask(a: i32, b: i32, c: i32) -> i32 { return __builtin_ia32_getmantss_round_mask(a, b, 0, c, -1, 4); }
fn test_mm_mask_i32gather_epi32(a: i32, b: i32, c: i32, mask: i32) -> i32 { return __builtin_ia32_gatherd_d(a, b, c, mask, 2); }
fn test_mm512_shldi_epi64(a: i32, b: i32) -> i32 { return __builtin_ia32_vpshldq512(a, b, 0); }
fn test_mm512_shldi_epi32(a: i32, b: i32) -> i32 { return __builtin_ia32_vpshldd512(a, b, 0); }
fn test_mm512_shldi_epi16(a: i32, b: i32) -> i32 { return __builtin_ia32_vpshldw512(a, b, 0); }
fn test_mm512_shrdi_epi64(a: i32, b: i32) -> i32 { return __builtin_ia32_vpshrdq512(a, b, 0); }
fn test_mm512_shrdi_epi32(a: i32, b: i32) -> i32 { return __builtin_ia32_vpshrdd512(a, b, 0); }
fn test_mm512_shrdi_epi16(a: i32, b: i32) -> i32 { return __builtin_ia32_vpshrdw512(a, b, 0); }
fn test_mm256_shldi_epi64(a: i32, b: i32) -> i32 { return __builtin_ia32_vpshldq256(a, b, 0); }
fn test_mm128_shldi_epi64(a: i32, b: i32) -> i32 { return __builtin_ia32_vpshldq128(a, b, 0); }
fn test_mm256_shldi_epi32(a: i32, b: i32) -> i32 { return __builtin_ia32_vpshldd256(a, b, 0); }
fn test_mm128_shldi_epi32(a: i32, b: i32) -> i32 { return __builtin_ia32_vpshldd128(a, b, 0); }
fn test_mm256_shldi_epi16(a: i32, b: i32) -> i32 { return __builtin_ia32_vpshldw256(a, b, 0); }
fn test_mm128_shldi_epi16(a: i32, b: i32) -> i32 { return __builtin_ia32_vpshldw128(a, b, 0); }
fn test_mm256_shrdi_epi64(a: i32, b: i32) -> i32 { return __builtin_ia32_vpshrdq256(a, b, 0); }
fn test_mm128_shrdi_epi64(a: i32, b: i32) -> i32 { return __builtin_ia32_vpshrdq128(a, b, 0); }
fn test_mm256_shrdi_epi32(a: i32, b: i32) -> i32 { return __builtin_ia32_vpshrdd256(a, b, 0); }
fn test_mm128_shrdi_epi32(a: i32, b: i32) -> i32 { return __builtin_ia32_vpshrdd128(a, b, 0); }
fn test_mm256_shrdi_epi16(a: i32, b: i32) -> i32 { return __builtin_ia32_vpshrdw256(a, b, 0); }
fn test_mm128_shrdi_epi16(a: i32, b: i32) -> i32 { return __builtin_ia32_vpshrdw128(a, b, 0); }
fn test_lwpins32(a: i32, b: i32, c: i32) -> i32 { return __builtin_ia32_lwpins32(a, b, 0); }
fn test_lwpval32(a: i32, b: i32, c: i32) -> i32 { __builtin_ia32_lwpval32(a, b, 0); return 0; }
fn test_lwpins64(a: i32, b: i32, c: i32) -> i32 { return __builtin_ia32_lwpins64(a, b, 0); }
fn test_lwpval64(a: i32, b: i32, c: i32) -> i32 { __builtin_ia32_lwpval64(a, b, 0); return 0; }
fn main() -> i32 {
    var bad: i32 = 0;
    bad += call_x86_32_builtins();
    bad += test__builtin_ia32_cmpps(0, 0);
    bad += test__builtin_ia32_cmppd(0, 0);
    bad += test__builtin_ia32_cmpss(0, 0);
    bad += test__builtin_ia32_cmpsd(0, 0);
    bad += test__builtin_ia32_cmpps512_mask(0, 0);
    bad += test__builtin_ia32_cmppd512_mask(0, 0);
    bad += test__builtin_ia32_vpcomub(0, 0);
    bad += test__builtin_ia32_vpcomuw(0, 0);
    bad += test__builtin_ia32_vpcomud(0, 0);
    bad += test__builtin_ia32_vpcomuq(0, 0);
    bad += test__builtin_ia32_vpcomb(0, 0);
    bad += test__builtin_ia32_vpcomw(0, 0);
    bad += test__builtin_ia32_vpcomd(0, 0);
    bad += test__builtin_ia32_vpcomq(0, 0);
    bad += test__builtin_ia32_cmpps512_mask_rounding(0, 0, 0);
    bad += test__builtin_ia32_cmpps512_mask_rounding_cur_dir(0, 0, 0);
    bad += test__builtin_ia32_cmpps512_mask_rounding_sae1(0, 0, 0);
    bad += test__builtin_ia32_cmpps512_mask_rounding_sae2(0, 0, 0);
    bad += test__builtin_ia32_getmantps512_mask(0, 0);
    bad += test__builtin_ia32_getmantss_round_mask(0, 0, 0);
    bad += test_mm_mask_i32gather_epi32(0, 0, 0, 0);
    bad += test_mm512_shldi_epi64(0, 0);
    bad += test_mm512_shldi_epi32(0, 0);
    bad += test_mm512_shldi_epi16(0, 0);
    bad += test_mm512_shrdi_epi64(0, 0);
    bad += test_mm512_shrdi_epi32(0, 0);
    bad += test_mm512_shrdi_epi16(0, 0);
    bad += test_mm256_shldi_epi64(0, 0);
    bad += test_mm128_shldi_epi64(0, 0);
    bad += test_mm256_shldi_epi32(0, 0);
    bad += test_mm128_shldi_epi32(0, 0);
    bad += test_mm256_shldi_epi16(0, 0);
    bad += test_mm128_shldi_epi16(0, 0);
    bad += test_mm256_shrdi_epi64(0, 0);
    bad += test_mm128_shrdi_epi64(0, 0);
    bad += test_mm256_shrdi_epi32(0, 0);
    bad += test_mm128_shrdi_epi32(0, 0);
    bad += test_mm256_shrdi_epi16(0, 0);
    bad += test_mm128_shrdi_epi16(0, 0);
    bad += test_lwpins32(0, 0, 0);
    bad += test_lwpval32(0, 0, 0);
    bad += test_lwpins64(0, 0, 0);
    bad += test_lwpval64(0, 0, 0);
    if (bad == 42) { return 0; }
    return 1;
}
