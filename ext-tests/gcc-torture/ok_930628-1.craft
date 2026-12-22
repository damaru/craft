// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/930628-1.c
// tags: portable c89 needs-libc
// c-note: the anonymous struct is named Tp and its field f is renamed
// c-note: ff; double array parameters decay to ptr f64 and the pointer
// c-note: equality test is inside unsafe; &tp[i][ki].x[mi][0] supplies
// c-note: the decayed row pointers.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
struct Tp { ff: [3]i32, x: [1][2]f64 }
fn f(x_in: ptr f64, y_in: ptr f64) -> void {
    var x: ptr f64 = x_in;
    var y: ptr f64 = y_in;
    unsafe {
        if (x == y) {
            abort();
        }
    }
}
fn main() -> i32 {
    var tpz: Tp = Tp { ff: [0, 0, 0], x: [[0.0, 0.0]] };
    var tp: [4][2]Tp = [[tpz, ..], ..];
    var bdm: [4][2][4][2]f32 = [[[[0.0, 0.0], ..], ..], ..];
    for (var i: i32 = 0; i < 4; i += 1) {
        for (var j: i32 = i; j < 4; j += 1) {
            for (var ki: i32 = 0; ki < 2; ki += 1) {
                for (var kj: i32 = 0; kj < 2; kj += 1) {
                    if ((j == i) && (ki == kj)) {
                        bdm[i as usize][ki as usize][j as usize][kj as usize] = 1000.0;
                    } else {
                        for (var mi: i32 = 0; mi < 1; mi += 1) {
                            for (var mj: i32 = 0; mj < 1; mj += 1) {
                                f((&tp[i as usize][ki as usize].x[mi as usize][0 as usize]) as ptr f64, (&tp[j as usize][kj as usize].x[mj as usize][0 as usize]) as ptr f64);
                            }
                        }
                        bdm[i as usize][ki as usize][j as usize][kj as usize] = 1000.0;
                    }
                }
            }
        }
    }
    exit(0);
    return 0;
}
