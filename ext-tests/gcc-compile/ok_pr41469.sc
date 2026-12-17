// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr41469.c
// tags: portable c89
// c-note: dg exception lines dropped. The VLA char v[i] with i == 1 is
// c-note: concretised to a [1]c_char array.
fn af(a: ptr void) -> void {
}
fn bf() -> void {
    var i: i32 = 1;
    var v: [1]c_char = [0];
    af((&v[0]) as ptr void);
}
