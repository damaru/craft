// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr83051.c
// tags: portable c89
// c-note: the compound bitwise expressions in fn1 are sequenced through
// c-note: i32 locals with every operator parenthesized (C precedence:
// c-note: shifts bind tighter than ^, which binds looser than &); indexes
// c-note: into the global a are cast to usize inside unsafe.
var a: [1]i32 = [0];
var b: i32 = 0;
var c: i32 = 0;
var d: i32 = 0;
var e: i32 = 0;
var f: i32 = 0;
var g: i32 = 0;
var h: i32 = 0;
fn fn1(p: i32) -> void {
    unsafe {
        var i1: i32 = b ^ (c & 5);
        var i2: i32 = (b ^ c) & 5;
        var t1: i32 = b >> 8;
        var t2: i32 = a[i1 as usize] >> 8;
        var t3: i32 = a[i2 as usize];
        b = (t1 ^ t2) ^ t3;
        i2 = (b ^ c) & 5;
        b = (b >> 8) ^ a[i2 as usize];
    }
}
fn fn2() -> void {
    unsafe {
        var k: i32 = 0;
        while (true) {
            while (e != 0) {
                while (g != 0) {
                    while (h != 0) {
                        for (k = 0; k < 6; k += 1) {
                            while (f != 0) {
                                fn1(0);
                            }
                        }
                    }
                }
                fn1(0);
                fn1(0);
                fn1(0);
            }
        }
    }
}
fn main() -> i32 {
    fn2();
    return 0;
}
