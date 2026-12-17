// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/consec.c
// tags: portable c89 gcc-ext
// c-note: K&R definition normalised (int *a, *b in the declaration
// c-note: list; c/d are implicit int). sequence is implicitly
// c-note: declared in C and called with both 4 and 6 arguments of
// c-note: mixed type, so it is concretised as a variadic extern "C"
// c-note: function. ((int *) glob) casts the global int to a pointer
// c-note: to store through, done inside unsafe. glob is read inside
// c-note: unsafe. The dg lines are dropped.
var glob: i32 = 0;
extern "C" {
    fn sequence(...) -> void;
}
fn conseq(a: ptr i32, b: ptr i32, c: i32, d: i32) -> void {
    unsafe {
        a[2 as usize] = d;
        a[1 as usize] = c;
    }
    sequence(a, b, c, d);
    sequence(d, c, b, a);
    unsafe {
        b[0 as usize] = 0;
        b[1 as usize] = 123;
        a[0 as usize] = 321;
        a[1 as usize] = 0;
    }
    sequence(111, 0, 0, 222, 0, 333);
    unsafe {
        var gp: ptr i32 = glob as ptr i32;
        gp[2 as usize] = c;
        gp[3 as usize] = d;
    }
}
