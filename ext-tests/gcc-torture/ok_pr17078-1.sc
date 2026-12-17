// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr17078-1.c
// tags: portable c89 needs-libc
// c-note: the goto into the if(0) block is rewritten in structured form:
// c-note: the goto always lands on the i = 0 assignment and bypasses the
// c-note: else branch, so the body is just i = 0. The write through the
// c-note: copied pointer parameter is inside unsafe.
extern "C" {
    fn abort() -> void;
}
fn test1(ptrv: ptr i32) -> void {
    var pp: ptr i32 = ptrv;
    var i: i32 = 0;
    unsafe { *pp = i; }
}
fn main() -> i32 {
    var i: i32 = 1;
    test1((&i) as ptr i32);
    if (i != 0) { abort(); }
    return 0;
}
