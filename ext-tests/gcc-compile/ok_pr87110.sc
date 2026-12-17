// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr87110.c
// tags: portable c99
// c-note: the VLA struct d j[h] is concretized to [1]d (only j[0] is
// c-note: used); the discarded compound literal in the loop body is
// c-note: dropped, leaving the empty loop over g.
enum a {
    b,
    c
}
struct d {
    e: bool,
    f: a
}
var g: i32 = 0;
var h: i32 = 0;
fn i() -> void {
    var j: [1]d = [d { f: a.c }, ..];
    j[0 as usize] = d { f: a.c };
    unsafe {
        while (g != 0) {
        }
    }
}
