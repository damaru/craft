// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20021119-1.c
// tags: portable c89
// c-note: K&R foo() normalises to foo(); the uninitialised locals are
// c-note: zero-initialised.
fn foo() -> void {
    var i: c_uint = 0;
    var j: c_uint = 0;
    j = i >> 240;
}
