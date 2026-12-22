// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/pr61854-1.c
// tags: portable needs-cpp c89 needs-libc
// c-note: dg-do run -std=c89; -std=c89 disables // comments, so
// c-note: "1 //**/ 2" is 1 followed by the commented-out 2 and the
// c-note: initializer is 1 (the newline ends the // comment in c89
// c-note: mode's phase 3 splice quirk, the 2 is comment text, and the
// c-note: ";" on the next line terminates the declaration).
// c-note: __builtin_abort() becomes abort() from stdlib, hand-declared.
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    var i: c_int = 1;
    var j: c_int = 1;
    if (i != 0 || j != 0) {
        abort();
    }
    return 0;
}
