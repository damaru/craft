// source: refs/chibicc/test/vla.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// run: OK
// c-note: ASSERT(x, y) from test.h is expanded by hand to chk(x, y) calls;
// c-note: chk carries the abort-on-mismatch if. VLAs have no SafeC
// c-note: equivalent; each is concretized to the fixed size the test
// c-note: instantiates (n = 5, 8, 10, 3 as written). Sizes of dereferenced
// c-note: pointer-to-VLA levels use the concretized array types.
use libc = cinclude("stdlib.h");
use io = cinclude("stdio.h");
fn chk(e: i32, a: i32) -> void {
    if (a != e) {
        libc.abort();
    }
}
type PtrVLA = ptr [10][12]i32;
fn main() -> i32 {
    chk(20, { var x: [5]i32 = [0, 0, 0, 0, 0]; sizeof(typeof(x)) as i32 });
    chk(384, { var x: [6][16]i32 = [[0, ..], ..]; sizeof(typeof(x)) as i32 });
    chk(8, { var x: PtrVLA = null; sizeof(typeof(x)) as i32 });
    chk(480, sizeof([10][12]i32) as i32);
    chk(48, sizeof([12]i32) as i32);
    chk(4, sizeof(i32) as i32);
    chk(60, { var x: [5][3]i32 = [[0, 0, 0], [0, 0, 0], [0, 0, 0], [0, 0, 0], [0, 0, 0]]; sizeof(typeof(x)) as i32 });
    chk(12, { var x: [5][3]i32 = [[0, 0, 0], [0, 0, 0], [0, 0, 0], [0, 0, 0], [0, 0, 0]]; sizeof([3]i32) as i32 });
    chk(60, { var x: [3][5]i32 = [[0, 0, 0, 0, 0], [0, 0, 0, 0, 0], [0, 0, 0, 0, 0]]; sizeof(typeof(x)) as i32 });
    chk(20, { var x: [3][5]i32 = [[0, 0, 0, 0, 0], [0, 0, 0, 0, 0], [0, 0, 0, 0, 0]]; sizeof([5]i32) as i32 });
    chk(0, {
        var x: [11][16]i32 = [[0, ..], ..];
        var p: ptr i32 = (&x[0][0]) as ptr i32;
        unsafe {
            for (var i: i32 = 0; i < 176; i += 1) {
                p[i as usize] = i;
            }
        }
        x[0][0]
    });
    chk(5, {
        var x: [11][16]i32 = [[0, ..], ..];
        var p: ptr i32 = (&x[0][0]) as ptr i32;
        unsafe {
            for (var i: i32 = 0; i < 176; i += 1) {
                p[i as usize] = i;
            }
        }
        x[0][5]
    });
    chk(82, {
        var x: [11][16]i32 = [[0, ..], ..];
        var p: ptr i32 = (&x[0][0]) as ptr i32;
        unsafe {
            for (var i: i32 = 0; i < 176; i += 1) {
                p[i as usize] = i;
            }
        }
        x[5][2]
    });
    chk(10, sizeof([2][5]c_char) as i32);
    var r: c_int = io.printf("OK\n");
    return 0;
}