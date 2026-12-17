// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20030716-1.c
// tags: portable c89 gcc-ext
// c-note: the VLA parameter int A[i+1] decays to a ptr i32 (as in
// c-note: C); the GNU nested function bar is lifted to a top-level
// c-note: bar_lifted taking A and i as parameters (SafeC has no
// c-note: nested functions); it was never called.
extern "C" {
    fn baz(i: i32) -> void;
}
fn bar_lifted(ap: ptr i32, i: i32) -> void {
    var v: i32 = 0;
    unsafe {
        v = ap[i as usize];
    }
    baz(v);
}
fn foo(i: i32, ap: ptr i32) -> void {
    var j: i32 = 0;
    unsafe {
        j = ap[i as usize];
    }
}
