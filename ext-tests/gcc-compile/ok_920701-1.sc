// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/920701-1.c
// tags: portable c89 gcc-ext
// c-note: K&R definition normalised. The extern char arrays a and b
// c-note: become defined file-scope vars of size 1. Pointer subtraction
// c-note: is spelled as a usize difference inside unsafe, then added
// c-note: to a. The implicit-int return is normalised to ptr c_char.
var a: [1]c_char = [0];
var b: [1]c_char = [0];
fn f(c: ptr c_char) -> ptr c_char {
    unsafe {
        var ap: ptr c_char = (&a[0]) as ptr c_char;
        var bp: ptr c_char = (&b[0]) as ptr c_char;
        var off: usize = (bp as usize) - (c as usize);
        return ap + off;
    }
}
