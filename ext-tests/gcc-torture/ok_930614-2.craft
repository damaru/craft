// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/930614-2.c
// tags: portable c89 needs-libc
// c-note: the 4-D float array is zero-filled with nested repeat
// c-note: literals; both switch-free branches assign 0.8 as in C.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var x: [8][2][8][2]f32 = [[[[0.0, 0.0], ..], ..], ..];
    for (var i: i32 = 0; i < 8; i += 1) {
        for (var j: i32 = i; j < 8; j += 1) {
            for (var k: i32 = 0; k < 2; k += 1) {
                for (var l: i32 = 0; l < 2; l += 1) {
                    if ((i == j) && (k == l)) {
                        x[i as usize][k as usize][j as usize][l as usize] = 0.8;
                    } else {
                        x[i as usize][k as usize][j as usize][l as usize] = 0.8;
                    }
                    if (x[i as usize][k as usize][j as usize][l as usize] < 0.0) {
                        abort();
                    }
                }
            }
        }
    }
    exit(0);
    return 0;
}
