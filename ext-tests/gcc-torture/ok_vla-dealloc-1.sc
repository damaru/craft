// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/vla-dealloc-1.c
// tags: portable c99
// c-note: the VLA int x[n % 1000 + 1] is rewritten as a fixed [1000]i32;
// c-note: only x[0] and x[n % 1000] are written, so the fixed array
// c-note: preserves the test. The lab goto loop becomes a while loop
// c-note: (LIMIT is 1000000 since sizeof(int) > 2). volatile on p is
// c-note: dropped; p becomes a var global assigned inside unsafe.
var pvol: ptr void = null;
fn main() -> i32 {
    var n: i32 = 0;
    var x: [1000]i32 = [0, ..];
    unsafe {
        while (n < 1000000) {
            var idx: usize = (n % 1000) as usize;
            x[0] = 1;
            x[idx] = 2;
            pvol = (&x[0]) as ptr void;
            n += 1;
        }
    }
    return 0;
}
