// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr22630.c
// tags: portable c89 needs-libc
// c-note: the var global j is read/written and its address taken only
// c-note: inside unsafe blocks; !p becomes a null comparison.
extern "C" {
    fn abort() -> void;
}
var j: i32 = 0;
fn bla(r: ptr i32) -> void {
    var p: ptr i32 = r;
    var q: ptr i32 = r;
    if (p == null) {
        unsafe {
            p = (&j) as ptr i32;
        }
    }
    if (p != q) {
        unsafe {
            j = 1;
        }
    }
}
fn main() -> i32 {
    bla(null);
    unsafe {
        if (j == 0) {
            abort();
        }
    }
    return 0;
}
