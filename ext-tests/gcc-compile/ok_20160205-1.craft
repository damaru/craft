// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20160205-1.c
// tags: portable c99
// c-note: a becomes a var global array read inside unsafe through a
// c-note: local each iteration.
var a: [32]i32 = [0, ..];
fn fn1(d: i32) -> i32 {
    var c: i32 = 1;
    var b: i32 = 0;
    while (b < 32) {
        var av: i32 = 0;
        unsafe {
            av = a[b as usize];
        }
        if (av != 0) {
            c = 0;
        }
        b += 1;
    }
    return c;
}
