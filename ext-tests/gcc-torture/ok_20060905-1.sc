// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20060905-1.c
// tags: portable c89 needs-libc
// c-note: volatile on s is dropped; reads of the global s and the write to
// c-note: the global g are inside unsafe.
var s: [256][3]c_char = [[0 as c_char, 0 as c_char, 0 as c_char], ..];
var g: c_char = 0 as c_char;
extern "C" {
    fn abort() -> void;
}
fn dummy(a: c_char) -> void {
    unsafe {
        g = a;
    }
}
fn foo() -> i32 {
    var j: i32 = 0;
    unsafe {
        for (var i: i32 = 0; i < 256; i += 1) {
            if (i >= 128 && i < 256) {
                dummy(s[i - 128][0]);
                j += 1;
            }
        }
    }
    return j;
}
fn main() -> i32 {
    if (foo() != 128) {
        abort();
    }
    return 0;
}
