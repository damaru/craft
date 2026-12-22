// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20021007-1.c
// tags: portable c89
// c-note: K&R foo() normalises to foo(); i += j = 0 is sequenced; the
// c-note: uninitialised j is zero-initialised.
fn foo() -> void {
    var i: i32 = 0;
    var j: i32 = 0;
    j = 0;
    i = i + j;
}
