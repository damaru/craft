// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/920623-1.c
// tags: portable c89
// c-note: the post-decrement c-- used as a value is sequenced: the old
// c-note: value is saved, c is decremented, then f is called with it.
fn f(var c: i32) -> i32 {
    var old: i32 = c;
    c -= 1;
    return f(old);
}
fn g() -> void {
}
