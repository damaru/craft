// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20080522-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: noinline attributes dropped. static i/p become file-scope gi/gp;
// c-note: gp is set in main inside unsafe (item-level borrow of a global is
// c-note: E401). Global accesses in foo/bar are in unsafe via local copies.
var gi: i32 = 0;
var gp: ptr i32 = null;
extern "C" {
    fn abort() -> void;
}
fn foo(q: ptr i32) -> i32 {
    var qp: ptr i32 = q;
    unsafe {
        var pp: ptr i32 = gp;
        *pp = 1;
        *qp = 2;
        return *pp;
    }
}
fn bar(q: ptr i32) -> i32 {
    var qp: ptr i32 = q;
    unsafe {
        var pp: ptr i32 = gp;
        *qp = 2;
        *pp = 1;
        return *qp;
    }
}
fn main() -> i32 {
    var j: i32 = 0;
    unsafe {
        gp = (&gi) as ptr i32;
        if (foo((&gi) as ptr i32) != 2) {
            abort();
        }
        if (bar((&gi) as ptr i32) != 1) {
            abort();
        }
    }
    if (foo((&j) as ptr i32) != 1) {
        abort();
    }
    if (j != 2) {
        abort();
    }
    if (bar((&j) as ptr i32) != 2) {
        abort();
    }
    if (j != 2) {
        abort();
    }
    return 0;
}
