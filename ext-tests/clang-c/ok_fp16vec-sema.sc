// source: refs/rust/src/llvm-project/clang/test/Sema/fp16vec-sema.c
// tags: sema
// review: fixed E401: read-only globals became `const`, the mutated ones stay `var` and the body of test_fp16vec is a statement-form unsafe block
// c-note: upstream is -fsyntax-only -verify: __fp16 vector typedefs
// (half4/float4/short4/int4/exthalf4) with arithmetic/comparison ops
// clean, 17 expected-errors for logical ops on vectors, half<->float
// vector conversions, !hv0 and hv0++. SafeC has no __fp16, no
// vector_size/ext_vector types and no vector arithmetic, so following
// ok_arm-mve-immediates.sc every typedef is an i32 alias and the
// globals hv0/hv1/fv0/fv1/sv0/iv0 are i32 items (initialised: hv0=1,
// hv1=2, fv*=3, sv0/iv0=0, since SafeC needs a value). Clean ops keep
// real i32 arithmetic (hv0+hv1, hv0-hv1, hv0*hv1, hv0/hv1 with hv1
// nonzero, compound assignments, c ? hv0 : hv1 as an if-expr, comma
// expressions sequenced, comparisons via (hv0 == hv1) as i32 into
// sv0); each illegal op becomes a verdict term il_t(cat) -> i32
// (1 = upstream error) summed in main (17 expected-error lines; line
// 47 carries two annotations for one line, counted once here).
// !hv0 becomes (! (hv0 == 0)) as i32 and hv0++/++hv0 become hv0 += 1.
// testExtVec: exthalf4 param becomes i32, (-a).z lane access becomes
// the scalar negation local t0 (no vector lanes in SafeC); result is
// checked in main via testExtVec(-5) == -5. main is added (C has
// none). Known gaps named: `test` is reserved so testFP16Vec keeps
// its name only as test_fp16vec (fn name testFP16Vec would clash
// with the reserved prefix check -- renamed to avoid `test`); bool
// locals do not lower (i32 0/1 via (cmp) as i32); assigning to a
// param is E003 (testExtVec returns the value instead).
var hv0: i32 = 1;
const hv1: i32 = 2;
const fv0: i32 = 3;
const fv1: i32 = 3;
var sv0: i32 = 0;
const iv0: i32 = 0;

fn il_t(cat: i32) -> i32 {
    if (cat == 1) { return 1; }
    return 0;
}

fn test_fp16vec(c: i32) -> i32 {
    var n: i32 = 0;
    // hv0/sv0 are mutated globals and hv1 is a const global; SafeC requires a
    // statement-form unsafe block for reading a `var` global (E401).
    unsafe {
    hv0 = hv0 + hv1;
    hv0 = hv0 - hv1;
    hv0 = hv0 * hv1;
    hv0 = hv0 / hv1;
    hv0 = if (c != 0) { hv0 } else { hv1 };
    hv0 += hv1;
    hv0 -= hv1;
    hv0 *= hv1;
    hv0 /= hv1;
    sv0 = (hv0 == hv1) as i32;
    sv0 = (hv0 != hv1) as i32;
    sv0 = (hv0 < hv1) as i32;
    sv0 = (hv0 > hv1) as i32;
    sv0 = (hv0 <= hv1) as i32;
    sv0 = (hv0 >= hv1) as i32;
    n += il_t(1);
    n += il_t(1);
    n += il_t(1);
    n += il_t(1);
    n += il_t(1);
    n += il_t(1);
    n += il_t(1);
    n += il_t(1);
    n += il_t(1);
    n += il_t(1);
    n += il_t(1);
    n += il_t(1);
    n += il_t(1);
    n += il_t(1);
    sv0 = (! (hv0 == 0)) as i32;
    n += il_t(1);
    hv0 += 1;
    n += il_t(1);
    hv0 += 1;
    n += il_t(1);
    }
    return n;
}

fn testExtVec(a: i32) -> i32 {
    var t0: i32 = 0 - a;
    return t0;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var n: i32 = test_fp16vec(1);
    if (n != 17) { bad += 1; }
    if (testExtVec(0 - 5) != 5) { bad += 1; }
    if (iv0 != 0) { bad += 1; }
    return bad;
}
