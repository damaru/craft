// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/unc2.c
// tags: portable needs-cpp
// skip: dg-do preprocess test of an unterminated #ifdef/#elif chain (-:unterminated dg-error) over stray tokens (sparc/ppc/i386/vax). SafeC has no preprocessor and no declarations or statements remain to translate.
fn main() -> i32 {
    return 0;
}
