// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/loop-11.c
// tags: portable c89 needs-libc
// c-note: the static array is a var global; its writes/reads are in
// c-note: unsafe, and the two loops use distinct loop variables.
extern "C" {
    fn abort() -> void;
}
var a: [199]i32 = [0, ..];
fn foo() -> void {
    for (var i: i32 = 198; i >= 0; i -= 1) {
        unsafe {
            a[i] = i;
        }
    }
}
fn main() -> i32 {
    foo();
    for (var i2: i32 = 0; i2 < 199; i2 += 1) {
        var v: i32 = 0;
        unsafe {
            v = a[i2];
        }
        if (v != i2) {
            abort();
        }
    }
    return 0;
}
