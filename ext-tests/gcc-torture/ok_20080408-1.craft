// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20080408-1.c
// tags: portable c89 needs-libc
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    var ssi: c_short = 126 as c_short;
    var usi: c_ushort = 65280 as c_ushort;
    var fail: i32 = if ((ssi as i32) < (usi as i32)) { 0 } else { 1 };
    if (fail != 0) {
        abort();
    }
    return 0;
}
