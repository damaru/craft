// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/990404-1.c
// tags: portable c89 needs-libc
// c-note: the inner loop's i is renamed ii (it shadows the outer i,
// c-note: which is unused and dropped); global x accesses are in
// c-note: unsafe.
var x: [10]i32 = [0, 1, 2, 3, 4, 5, 6, 7, 8, 9];
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var niterations: i32 = 0;
    while (true) {
        var ii: i32 = 0;
        var mi: i32 = 0;
        var max: i32 = 0;
        unsafe {
            for (ii = 0; ii < 10; ii += 1) {
                if (x[ii] > max) {
                    max = x[ii];
                    mi = ii;
                }
            }
            if (max == 0) {
                break;
            }
            x[mi] = 0;
        }
        niterations += 1;
        if (niterations > 10) {
            abort();
        }
    }
    exit(0);
    return 0;
}
