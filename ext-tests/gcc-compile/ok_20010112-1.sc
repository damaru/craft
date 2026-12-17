// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20010112-1.c
// tags: portable c89 gcc-ext needs-cpp
// c-note: the REGISTER macro resolves to its empty (other-architecture)
// c-note: branch here, so the register asm binding is dropped; the plain
// c-note: initialised local remains.
fn f() -> void {
    var i: i32 = 3;
}