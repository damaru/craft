// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20041126-1.c
// tags: portable c89 needs-libc
// c-note: check takes a predeclared i so the second C for loop (which
// c-note: continues with i) becomes a while; indexing p is inside unsafe.
extern "C" {
    fn abort() -> void;
    fn abs(x: i32) -> i32;
}
fn check(p: ptr i32) -> i32 {
    var i: i32 = 0;
    unsafe {
        while (i < 5) {
            if (p[i as usize] != 0) {
                abort();
            }
            i += 1;
        }
        while (i < 10) {
            if (p[i as usize] != i + 1) {
                abort();
            }
            i += 1;
        }
    }
    return 0;
}
fn main() -> i32 {
    var a: [10]i32 = [1, 2, 3, 4, 5, 6, 7, 8, 9, 10];
    var i: i32 = 0;
    for (i = -5; i < 0; i += 1) {
        var idx: i32 = abs(i - 10) - 11;
        unsafe {
            a[idx as usize] = 0;
        }
    }
    check((&a[0]) as ptr i32);
    return 0;
}
