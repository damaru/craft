// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/pr28227.c
// tags: portable needs-cpp needs-libc c99
// c-note: dg-do preprocess; "#ifdef defined" must not crash — `defined`
// c-note: is not a defined macro, so the guard is false and `#ifndef
// c-note: defined` is true; both empty groups resolve by hand to
// c-note: nothing, leaving only the file-scope `int x;`.
var x: i32 = 0;
