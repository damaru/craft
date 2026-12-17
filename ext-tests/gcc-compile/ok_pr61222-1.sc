// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr61222-1.c
// tags: portable c89
// c-note: Global reads and writes are sequenced in unsafe blocks. The (b ==
// c-note: 0) bool is cast to i32 before ^ because ^ is not defined on bool.
var a: i32 = 0;
var b: i32 = 0;
var d: i32 = 0;
var e: i32 = 0;
var c: c_char = 0;
fn foo() -> void {
    while (true) {
        var av: i32 = 0;
        unsafe {
            av = a;
            if (av == 0) {
                break;
            }
            a = a + 1;
            d = ((b == 0) as i32) ^ (129 + av);
            c = (d * 9) as c_char;
            e = (c < 1 as c_char) as i32;
        }
        var ev: i32 = 0;
        unsafe {
            ev = e;
        }
        if (ev != 0) {
            while (true) {
            }
        }
    }
}
fn main() -> i32 {
    foo();
    return 0;
}
