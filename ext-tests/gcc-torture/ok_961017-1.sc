// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/961017-1.c
// tags: portable c89 needs-libc
// c-note: do-while becomes while(true) with the --z decrement and
// c-note: its test sequenced at the end of the body (c-note: the
// c-note: decrement is written as an explicit subtraction).
extern "C" {
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var z: c_uchar = 0;
    while (true) {
        z = z - (1 as c_uchar);
        if (z == (0 as c_uchar)) {
            break;
        }
    }
    exit(0);
    return 0;
}
