// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/cmdlne-dU-16.c
// tags: portable needs-cpp needs-libc c89
// c-note: dg-do preprocess -nostdinc -P -dU (plus a Solaris-only
// c-note: -std=c89 variant); __STDC__ is a predefined macro (1), so the
// c-note: #ifdef __STDC__ branch is taken (empty anyway) and the only
// c-note: -dU dump line is "#define __STDC__ 1". SafeC has no
// c-note: preprocessor and no __STDC__, so only main remains
// c-note: (compile-only C file, no main originally).
fn main() -> i32 {
    return 0;
}
