// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/embed-18.c
// tags: portable needs-cpp c23
// skip: a dg-do compile test (-std=c23 --embed-dir=...) whose whole
// content is one constexpr array initialised by
// "#embed <magna-carta.txt>". SafeC has no preprocessor, no #embed
// and no constexpr, and the file it embeds (magna-carta.txt, 17893
// bytes) lives outside the C source tree with no SafeC spelling,
// so nothing translatable remains.
fn main() -> i32 {
    return 0;
}
