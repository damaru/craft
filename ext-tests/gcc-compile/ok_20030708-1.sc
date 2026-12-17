// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20030708-1.c
// tags: portable c89
// c-note: the extern const char a[] becomes a var global [1]c_char;
// c-note: the pointer ordering comparison is inside unsafe.
var a: [1]c_char = [0];
fn foo(p: ptr const c_char) -> i32 {
    var gt: bool = false;
    var ap: ptr const c_char = null;
    unsafe {
        ap = (&a[0]) as ptr const c_char;
        gt = p > ap;
    }
    if (gt) {
        return 0;
    }
    return 2;
}
