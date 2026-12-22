// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr56250.c
// tags: portable c89 needs-libc
// c-note: -1U is written (0 as c_uint) - 1.
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    var x: c_uint = 2 as c_uint;
    var y: c_uint = ((0 as c_uint) - (x / (2 as c_uint))) / (2 as c_uint);
    if (((0 as c_uint) - (1 as c_uint)) / x != y) {
        abort();
    }
    return 0;
}
