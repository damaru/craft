// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/loop-6.c
// tags: portable c89 needs-libc
// c-note: char is c_char (-1 is built as 0 - 1 in c_char); the for
// c-note: loop is a while loop so nbits keeps its post-loop value;
// c-note: the char assignment d = (1 << nbits) - 1 is an explicit
// c-note: as c_char conversion of the i32 result.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var c: c_char = (0 as c_char) - 1;
    var d: c_char = 0;
    var nbits: i32 = 1;
    while (nbits < 100) {
        d = ((1 << nbits) - 1) as c_char;
        if (d == c) {
            break;
        }
        nbits += 1;
    }
    if (nbits == 100) {
        abort();
    }
    exit(0);
    return 0;
}
