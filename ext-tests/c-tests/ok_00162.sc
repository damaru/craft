// source: refs/c-testsuite/tests/single-exec/00162.c
// tags: portable c99 needs-cpp
// review: ok
// c-note: the C99 array/pointer parameter specifiers (const, static,
// volatile, restrict) and the unnamed int [5] parameters do not exist in
// SafeC and are dropped; every array parameter decays to ptr i32, so the
// repeated declarations of fooc, foos, foov, foor and foovm collapse into
// one definition each; fooc keeps the only body: x[3] = 42 has no Index
// impl on ptr i32, so it steps the pointer into y and stores through it;
// the #ifdef INVALID branch (wrongc, wrongvm and foovm's body) is dropped
fn foo(x: ptr i32) -> void { }
fn fooc(x: ptr i32) -> void { unsafe {
    var y: ptr i32 = x + 3;
    *y = 42;
} }
fn foos(x: ptr i32) -> void { }
fn foov(x: ptr i32) -> void { }
fn foor(x: ptr i32) -> void { }
fn foovm(x: ptr i32) -> void { }
fn main() -> i32 {
    return 0;
}
