// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr83298.c
// tags: portable c89 needs-libc
// c-note: the empty for body becomes a while loop; globals are in unsafe.
var a: i32 = 0;
var b: i32 = 0;
var c: i32 = 1;
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    unsafe {
        while (b < 1) {
            b += 1;
        }
        var prod: i32 = c * (((a < 1) as i32));
        if (prod == 0) {
            abort();
        }
    }
    return 0;
}
