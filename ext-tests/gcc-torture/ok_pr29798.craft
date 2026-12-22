// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr29798.c
// tags: portable c89 needs-libc
// c-note: oldrho is zero-initialised (in C it is uninitialised but
// c-note: only read on the second iteration, after being set).
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    var oldrho: f64 = 0.0;
    var beta: f64 = 0.0;
    var work: f64 = 1.0;
    for (var i: i32 = 1; i <= 2; i += 1) {
        var rho: f64 = work * work;
        if (i != 1) {
            beta = rho / oldrho;
        }
        if (beta == 1.0) {
            abort();
        }
        work = work / 2.0;
        oldrho = rho;
    }
    return 0;
}
