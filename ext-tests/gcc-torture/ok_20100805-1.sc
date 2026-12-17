// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20100805-1.c
// tags: portable c89 needs-libc
// c-note: sizeof(unsigned int)*8 resolved by hand to 32 bits (shift amount 31,
// c-note: call count 33). Mixed bitwise operators parenthesized. Parameter a is
// c-note: declared var because the C function assigns to it.
extern "C" {
    fn abort() -> void;
}
fn foo(var a: c_uint, b: c_uint) -> c_uint {
    a = a & (1 as c_uint);
    var i: c_uint = 0 as c_uint;
    while (i < b) {
        a = ((a << 1) | (a >> (31 as c_uint)));
        i += 1 as c_uint;
    }
    return a;
}
fn main() -> i32 {
    if (foo(1 as c_uint, 33 as c_uint) != 2 as c_uint) {
        abort();
    }
    return 0;
}
