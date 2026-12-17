// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr22348.c
// tags: portable c89 needs-libc
extern "C" {
    fn abort() -> void;
}
fn f(i: i32) -> void {
    if (i > 4 + 3 * 16) {
        abort();
    }
}
fn main() -> i32 {
    var buflen: c_uint = 4 + 3 * 16;
    for (var i: c_uint = 4; i < buflen; i += 3) {
        f(i as i32);
    }
    return 0;
}
