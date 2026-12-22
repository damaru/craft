// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20050217-1.c
// tags: portable c89 needs-cpp
// c-note: __SIZE_TYPE__ size_t becomes usize directly (no typedef
// c-note: alias); the C++-style void prototype of f becomes an
// c-note: extern "C" declaration. (Comment in the source is PR
// c-note: c++ headers; the prototype for g is kept as in C.)
extern "C" {
    fn f() -> void;
}
fn g(a: ptr void) -> void {
    var b: usize = 0;
    unsafe {
        b = a as usize;
    }
    match (b) {
        1 => { f(); }
        default => { }
    }
}
