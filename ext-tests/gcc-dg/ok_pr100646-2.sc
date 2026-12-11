// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/pr100646-2.c
// tags: portable needs-cpp c17
// c-note: dg-do compile (-fdirectives-only -std=c17); the whole file
// c-note: is "int main () { return 0; }" followed by a dg-warning
// c-note: comment and a trailing "// Not newline terminated\" line
// c-note: (backslash-newline at end of file), hand-resolved and
// c-note: written out directly; the EOF comment has no SafeC form.
fn main() -> i32 {
    return 0;
}
