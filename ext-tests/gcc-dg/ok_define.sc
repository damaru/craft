// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/trad/define.c
// tags: portable needs-cpp
// c-note: dg-do preprocess -traditional-cpp -DDEFINE1DEFINE
// c-note: -DDEFINE2DEFIN= ; the C file body is the two dg directives only
// c-note: (no code, no expected output), checking that traditional cpp
// c-note: accepts the command-line -D spellings; SafeC has no preprocessor
// c-note: or command-line defines, so the defines are recorded here and
// c-note: only main remains.
fn main() -> i32 {
    return 0;
}
