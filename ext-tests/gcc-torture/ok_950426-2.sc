// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/950426-2.c
// tags: portable c89 needs-libc
// c-note: -2147483647L - 1L is written as 0 - 2147483647 - 1 in
// c-note: c_long; shifts use c_long shift amounts (ca converted).
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var i: c_long = (0 as c_long) - (2147483647 as c_long) - (1 as c_long);
    var ca: c_char = (1 as c_char);
    if ((i >> (ca as c_long)) != ((0 as c_long) - (1073741824 as c_long))) {
        abort();
    }
    var sh: c_long = (0 as c_long) - (2000000000 as c_long);
    var amt: c_long = i / sh;
    if ((i >> amt) != ((0 as c_long) - (1073741824 as c_long))) {
        abort();
    }
    exit(0);
    return 0;
}
