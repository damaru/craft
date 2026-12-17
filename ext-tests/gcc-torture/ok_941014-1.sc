// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/941014-1.c
// tags: portable c89 needs-libc
// c-note: The empty body of f falls off the end in C (its value is
// c-note: never used); it returns 0 here. The address of f is taken
// c-note: through (&f) as ptr void, then cast to c_ulong, inside
// c-note: unsafe (a function value cannot be cast to usize, E314).
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(a: i32, b: i32) -> i32 {
    var _s: i32 = a + b;
    return 0;
}
fn main() -> i32 {
    var addr1: c_ulong = 0;
    var addr2: c_ulong = 0;
    unsafe {
        addr1 = ((&f) as ptr void) as c_ulong;
        addr1 += (5 as c_ulong);
        addr2 = (5 as c_ulong) + (((&f) as ptr void) as c_ulong);
    }
    if (addr1 != addr2) {
        abort();
    }
    exit(0);
    return 0;
}
