// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/loop-4b.c
// tags: portable c89 needs-libc
// c-note: the long counter is c_long and the hex constants are cast
// c-note: to c_long; the do/while loop is a while(true) loop with a
// c-note: trailing test; j <<= 1 is written j = j << 1.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f() -> i32 {
    var j: i32 = 1;
    var i: c_long = 0x60000000 as c_long;
    while (true) {
        j = j << 1;
        i += (0x10000000 as c_long);
        if (!(i < (0 as c_long) - (0x60000000 as c_long))) {
            break;
        }
    }
    return j;
}
fn main() -> i32 {
    if (f() != 2) {
        abort();
    }
    exit(0);
    return 0;
}
