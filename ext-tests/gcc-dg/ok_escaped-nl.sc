// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/trad/escaped-nl.c
// tags: portable needs-cpp
// c-note: dg-do preprocess; tests that an escaped newline inside the
// c-note: macro definition is skipped. Hand-expanded: the continued
// c-note: #define NUM \ newline 100 gives NUM = 100, and the #if NUM != 100
// c-note: branch is dead, so NUM is kept as a const. main added
// c-note: (preprocess-only C file, no main).
const NUM: i32 = 100;
fn main() -> i32 {
    return 0;
}
