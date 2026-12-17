// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/951204-1.c
// tags: portable c89 needs-libc
// c-note: the ptr parameter of f is aliased to a local pointer before
// c-note: dereferencing it for the store; dereferences are in unsafe.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(x: ptr c_char) -> void {
    var p: ptr c_char = x;
    unsafe {
        *p = 'x' as c_char;
    }
}
fn main() -> i32 {
    var x: c_char = 0;
    for (var i: i32 = 0; i < 100; i += 1) {
        var v: c_char = 0;
        f((&x) as ptr c_char);
        unsafe {
            v = x;
        }
        if (v != ('x' as c_char)) {
            abort();
        }
    }
    exit(0);
    return 0;
}
