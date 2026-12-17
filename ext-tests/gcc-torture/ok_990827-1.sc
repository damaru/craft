// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/990827-1.c
// tags: portable c89 needs-libc
// c-note: test is a reserved name in SafeC, renamed to checkfn; val++ is
// c-note: sequenced as val += 1.
extern "C" {
    fn abort() diverges;
    fn exit(status: c_int) -> void;
}
fn checkfn(one: c_uint, bit: c_uint) -> c_uint {
    var val: c_uint = bit & 1;
    var zero: c_uint = one >> 1;
    val += 1;
    return zero + (val >> 1);
}
fn main() -> i32 {
    if (checkfn(1, 0) != 0) {
        abort();
    }
    if (checkfn(1, 1) != 1) {
        abort();
    }
    if (checkfn(1, 65535) != 1) {
        abort();
    }
    exit(0);
    return 0;
}
