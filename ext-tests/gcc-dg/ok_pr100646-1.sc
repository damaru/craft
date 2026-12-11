// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/pr100646-1.c
// tags: portable needs-cpp c17
// c-note: dg-do compile (-fdirectives-only -std=c17); the whole file
// c-note: is "int main () { return 0; }" with a trailing
// c-note: "// Not newline terminated" comment, hand-resolved and
// c-note: written out directly.
fn main() -> i32 {
    return 0;
}
