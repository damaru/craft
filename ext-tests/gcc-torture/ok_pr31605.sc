// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr31605.c
// tags: portable c89 needs-libc
// c-note: parameter start is renamed start_v (start is a reserved
// c-note: name in SafeC); unsigned arithmetic is done in c_uint and
// c-note: converted to i32 for the signed comparison.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn put_field(start_v: c_uint, len: c_uint) -> void {
    var sum: c_uint = start_v + len;
    var cur: i32 = ((sum % (8 as c_uint)) as i32) - 8;
    if (cur > -8) {
        exit(0);
    }
}
fn main() -> i32 {
    put_field(0 as c_uint, 1 as c_uint);
    abort();
    return 0;
}
