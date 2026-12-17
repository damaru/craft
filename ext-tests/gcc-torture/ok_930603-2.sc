// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/930603-2.c
// tags: portable c89 needs-libc
// c-note: w is a file-scope var array, so its writes in f and its reads
// c-note: in main are inside unsafe.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
var w: [2][2]i32 = [[0, 0], [0, 0]];
fn f() -> void {
    unsafe {
        for (var i: i32 = 0; i < 2; i += 1) {
            for (var j: i32 = 0; j < 2; j += 1) {
                if (i == j) {
                    w[i as usize][j as usize] = 1;
                }
            }
        }
    }
}
fn main() -> i32 {
    unsafe {
        f();
        if (w[0][0] != 1 || w[1][1] != 1 || w[1][0] != 0 || w[0][1] != 0) {
            abort();
        }
    }
    exit(0);
    return 0;
}
