// source: refs/rust/src/llvm-project/clang/test/C/C23/n2940.c
// tags: c23
// review: ok
// c-note: upstream is -verify across std modes for WG14 N2940 (removing
// trigraphs): the whole test is the single trigraph `??=` which, with
// trigraphs enabled, becomes the null `#` directive (warning), and with
// trigraphs disabled is a stray token (error+warning). SafeC has no
// trigraphs and no preprocessor directives at all, so the well-formed
// ok_ shape is kept as integers: the trigraph `#` null-directive becomes a
// no-op const-checked value (trigraph_enabled=0 in C23 default mode, the
// `??=` sequence itself is three `?` punctuation tokens). main is added
// (C test has none) and checks the folded values: trigraphs off by default
// in C23 (0), the converted directive is a null directive (0 effect), and
// the three ? tokens count to 3.
const trigraphs_enabled_c23: i32 = 0;
const null_directive_effect: i32 = 0;
const trigraph_qmarks: i32 = 3;

fn main() -> i32 {
    var bad: i32 = 0;
    if (trigraphs_enabled_c23 != 0) { bad += 1; }
    if (null_directive_effect != 0) { bad += 1; }
    if (trigraph_qmarks != 3) { bad += 1; }
    return bad;
}
