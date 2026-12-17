// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/930527-1.c
// tags: portable c89
// c-note: the anonymous enum is named e and its members are
// c-note: qualified (e.e0/e.e1). The designated initializer
// c-note: [e0] = 0 fixes the array size at 1. The switch
// c-note: scrutinee 1 is concretized to the enumerator e.e1 (the
// c-note: same value); no default arm is needed as both members
// c-note: are covered.
enum e {
    e0,
    e1
}
var x: [1]i32 = [0, ..];
fn f() -> void {
    var v: e = e.e1;
    match (v) {
        e.e0 | e.e1 => {
        }
    }
}
