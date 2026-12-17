// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20001009-1.c
// tags: portable c89 needs-libc
// c-note: reading the var globals a and b is inside unsafe. (char) casts
// c-note: are explicit as c_char on each side of the comparison.
extern "C" {
    fn abort() -> void;
}
var a: i32 = 0;
var b: i32 = 0;
fn main() -> i32 {
    var c: i32 = -2;
    var d: i32 = 0xfe;
    var e: i32 = 0;
    var f: i32 = 0;
    unsafe {
        e = a & 1;
        f = b & 2;
    }
    if ((c | (e & f)) as c_char == d as c_char) {
        return 0;
    } else {
        abort();
    }
    return 0;
}
