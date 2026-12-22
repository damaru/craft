// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20030209-1.c
// tags: portable c89 needs-libc
// c-note: global x accesses are inside unsafe.
var x: [100][100]f64 = [[0.0, ..], ..];
extern "C" {
    fn abort() diverges;
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var i: i32 = 0;
    i = 99;
    unsafe {
        x[i][0] = 42.0;
        if (x[99][0] != 42.0) {
            abort();
        }
    }
    exit(0);
    return 0;
}
