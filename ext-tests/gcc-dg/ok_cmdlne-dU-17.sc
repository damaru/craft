// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/cmdlne-dU-17.c
// tags: portable needs-cpp needs-libc c89
// c-note: dg-do preprocess -nostdinc -P -dU (plus a Solaris-only
// c-note: -std=c89 variant); hand-expanded: the bare token __STDC__
// c-note: expands to 1 (it is a predefined macro), with -dU dump
// c-note: "#define __STDC__ 1" after it. SafeC has no preprocessor and
// c-note: no __STDC__, so only main remains (compile-only C file, no
// c-note: main originally).
fn main() -> i32 {
    return 0;
}
