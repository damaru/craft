// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/921218-2.c
// tags: portable c89 needs-libc
// c-note: the chain ul = us = l2 = s2 = -1 is sequenced right to left
// c-note: with an explicit conversion at each step, as C does.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f() -> c_ulong {
    var l2: c_long = 0 as c_long;
    var us: c_ushort = 0 as c_ushort;
    var ul: c_ulong = 0 as c_ulong;
    var s2: c_short = 0 as c_short;
    s2 = (0 - 1) as c_short;
    l2 = s2 as c_long;
    us = l2 as c_ushort;
    ul = us as c_ulong;
    return ul;
}
fn main() -> i32 {
    var expv: c_ulong = ((0 - 1) as c_ushort) as c_ulong;
    if (f() != expv) {
        abort();
    }
    exit(0);
    return 0;
}
