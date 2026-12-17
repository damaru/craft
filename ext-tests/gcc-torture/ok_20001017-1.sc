// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20001017-1.c
// tags: portable c89 needs-libc
// c-note: local double arrays are zero-initialised. Pointer comparison of C
// c-note: and Cref is inside unsafe; 'B' is passed as c_char.
extern "C" {
    fn abort() -> void;
}
fn bug(Cref: ptr f64, transb: c_char, m: i32, n: i32, k: i32,
       a: f64, A: ptr f64, fdA: i32, B: ptr f64, fdB: i32,
       b: f64, C: ptr f64, fdC: i32) -> void {
    unsafe {
        if (C != Cref) {
            abort();
        }
    }
}
fn main() -> i32 {
    var A: [1]f64 = [0.0];
    var B: [1]f64 = [0.0];
    var C: [1]f64 = [0.0];
    bug((&C[0]) as ptr f64, 'B' as c_char, 1, 2, 3, 4.0,
        (&A[0]) as ptr f64, 5, (&B[0]) as ptr f64, 6, 7.0,
        (&C[0]) as ptr f64, 8);
    return 0;
}
