// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/951128-1.c
// tags: portable c89
// c-note: the incomplete char a[] is concretized to a one-element array
// c-note: (SafeC array lengths must be known); only a[i] = 0 is kept.
var a: [1]c_char = [0];
fn f(i: i32) -> void {
    unsafe {
        a[i] = 0 as c_char;
    }
}
