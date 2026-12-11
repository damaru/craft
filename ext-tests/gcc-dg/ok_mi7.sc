// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/mi7.c
// tags: portable needs-cpp
// c-note: dg-do preprocess with -H; tests the ignore-redundant-include
// c-note: facility by checking the -H output shows mi7a.h and mi7b.h
// c-note: read twice each. SafeC has no preprocessor and no -H output,
// c-note: so the includes are hand-expanded: mi7a.h contains only a
// c-note: stray "::" line and an empty #ifndef GUARD1 block, and
// c-note: mi7b.h only an empty #ifndef GUARD2 block and a stray "::"
// c-note: line, so each inclusion twice expands to nothing
// c-note: translatable. main is added (preprocess-only C file, no main).
fn main() -> i32 {
    return 0;
}
