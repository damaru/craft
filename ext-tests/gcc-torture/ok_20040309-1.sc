// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20040309-1.c
// tags: portable c89 needs-libc
// c-note: unsigned short is c_ushort; the ternary returns a c_ushort
// c-note: converted to i32 on return, and call literals are cast.
extern "C" {
    fn abort() -> void;
}
fn foo(x: c_ushort) -> i32 {
    var y: c_ushort = if (x > (32767 as c_ushort)) { x - (32768 as c_ushort) } else { 0 as c_ushort };
    return y as i32;
}
fn main() -> i32 {
    if (foo(0 as c_ushort) != 0) {
        abort();
    }
    if (foo(32767 as c_ushort) != 0) {
        abort();
    }
    if (foo(32768 as c_ushort) != 0) {
        abort();
    }
    if (foo(32769 as c_ushort) != 1) {
        abort();
    }
    if (foo(65535 as c_ushort) != 32767) {
        abort();
    }
    return 0;
}
