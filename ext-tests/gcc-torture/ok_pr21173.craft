// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr21173.c
// tags: portable c89 needs-libc
// c-note: pointer subtraction p - &q is not defined on ptr; both
// c-note: pointers are cast to usize inside unsafe and subtracted, and
// c-note: the result is added to each a[i] through a usize cast back to
// c-note: ptr void. File-scope vars q/a are accessed inside unsafe.
extern "C" {
    fn abort() -> void;
}
var q: c_char = 0;
var a_ptrs: [2]ptr void = [null, null];
fn foo(p: ptr c_char) -> void {
    var pp: ptr c_char = p;
    var diff: usize = 0;
    unsafe {
        diff = (pp as usize) - (((&q) as ptr c_char) as usize);
    }
    for (var i: i32 = 0; i < 2; i += 1) {
        unsafe {
            var cur: ptr void = a_ptrs[i as usize];
            a_ptrs[i as usize] = (((cur as usize) + diff) as ptr void);
        }
    }
}
fn main() -> i32 {
    var qp: ptr c_char = null;
    unsafe { qp = (&q) as ptr c_char; }
    foo(qp);
    for (var i: i32 = 0; i < 2; i += 1) {
        var cur: ptr void = null;
        unsafe { cur = a_ptrs[i as usize]; }
        if (cur != null) { abort(); }
    }
    return 0;
}
