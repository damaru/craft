// source: refs/rust/src/llvm-project/clang/test/Sema/warn-shadow-intrinsics.c
// tags: sema
// review: fixed _mm_slli/srli_si128 to the real 128-bit byte shift and corrected the assertions
// c-note: upstream is -fsyntax-only -Wshadow over <emmintrin.h>: the
// __m128i local qf is assigned the result of nested _mm_setzero_si128 /
// _mm_add_epi64 / _mm_slli_si128 / _mm_srli_si128 macros and must not
// produce a useless shadow warning. SafeC has no SSE vector types, no
// <emmintrin.h> and no warning surface, so __m128i becomes a lane-field
// struct M128 { lo: i64, hi: i64 } (a vector return would be invalid),
// and each _mm_* intrinsic becomes a small fn with the same operands:
// setzero returns the zero struct, add/slli/srli operate lane-wise on
// the 64-bit lanes, with the byte-shift amounts 8 and 8 of upstream applied
// as a real 128-bit byte shift (slli => {0, a.lo}, srli => {a.hi, 0}). Whether a
// shadow warning fires is unobservable in SafeC, so the check encoded
// here is behavioural instead: the nested expression is computed for
// real and main verifies the lane arithmetic. main is added (upstream
// has none).
struct M128 { lo: i64, hi: i64 }
fn _mm_setzero_si128() -> M128 { return M128 { lo: 0, hi: 0 }; }
fn _mm_add_epi64(a: M128, b: M128) -> M128 { return M128 { lo: a.lo + b.lo, hi: a.hi + b.hi }; }
fn _mm_srli_si128(a: M128, n: i32) -> M128 {
    if (n != 8) { return M128 { lo: 0 - 1, hi: 0 - 1 }; }
    return M128 { lo: a.hi, hi: 0 };
}
fn _mm_slli_si128(a: M128, n: i32) -> M128 {
    if (n != 8) { return M128 { lo: 0 - 1, hi: 0 - 1 }; }
    return M128 { lo: 0, hi: a.lo };
}
fn rdar10679282() -> i32 {
    var qf: M128 = _mm_setzero_si128();
    qf = _mm_slli_si128(_mm_add_epi64(qf, _mm_srli_si128(qf, 8)), 8);
    if (qf.lo != 0) { return 1; }
    if (qf.hi != 0) { return 2; }
    return 0;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (rdar10679282() != 0) { bad += 1; }
    var q: M128 = _mm_add_epi64(M128 { lo: 3, hi: 4 }, M128 { lo: 5, hi: 6 });
    if (q.lo != 8) { bad += 1; }
    if (q.hi != 10) { bad += 1; }
    if (_mm_slli_si128(q, 8).lo != 0) { bad += 1; }
    if (_mm_slli_si128(q, 8).hi != 8) { bad += 1; }
    if (_mm_srli_si128(q, 8).lo != 10) { bad += 1; }
    if (_mm_srli_si128(q, 8).hi != 0) { bad += 1; }
    if (_mm_srli_si128(q, 7).lo != -1) { bad += 1; }
    return bad;
}
