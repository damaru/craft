// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/loop-12.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the pure attribute is dropped (it only affects optimisation
// c-note: assumptions); p is a var global pointing into a c_char array
// c-note: holding "abc" then a newline (10 is written for the newline
// c-note: literal); reads/writes of p and *p are in unsafe.
var p: ptr c_char = null;
var text_arr: [5]c_char = ['a' as c_char, 'b' as c_char, 'c' as c_char, 10 as c_char, 0];
fn is_end_of_statement() -> i32 {
    var pp: ptr c_char = null;
    var ch: c_char = 0;
    unsafe {
        pp = p;
        ch = *pp;
    }
    if (ch == (10 as c_char) || ch == (';' as c_char) || ch == ('!' as c_char)) {
        return 1;
    }
    return 0;
}
fn foo() -> void {
    while (is_end_of_statement() == 0) {
        unsafe {
            p = p + 1;
        }
    }
}
fn main() -> i32 {
    unsafe {
        p = (&text_arr[0]) as ptr c_char;
    }
    foo();
    return 0;
}
