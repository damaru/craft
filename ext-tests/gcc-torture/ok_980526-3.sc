// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/980526-3.c
// tags: portable c89 needs-libc
// c-note: K&R compare parameters normalized to c_uint; ~(unsigned)2 is
// c-note: spelled ~(2 as c_uint) with explicit c_uint literals.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn compare(x: c_uint, y: c_uint) -> i32 {
    if (x == y) {
        return 0;
    } else {
        return 1;
    }
}
fn main() -> i32 {
    var i: c_uint = 5;
    var j: c_uint = 2;
    var k: c_uint = 0;
    var l: c_uint = 2;
    if (compare((5 as c_uint) % (~(2 as c_uint)), i % (~j)) != 0
        || compare(0 as c_uint, k % (~l)) != 0) {
        abort();
    } else {
        exit(0);
    }
    return 0;
}
