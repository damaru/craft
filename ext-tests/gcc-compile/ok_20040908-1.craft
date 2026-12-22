// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20040908-1.c
// tags: portable c89
// c-note: uninitialized i/d zero-initialized. The missing return on
// c-note: the fall-through paths added as return 0.0 (C value is
// c-note: indeterminate there).
extern "C" {
    fn bar() -> void;
}
fn foo() -> f64 {
    var i: i32 = 0;
    var d: f64 = 0.0;
    if (i != 0) {
        bar();
    } else if (d != 0.0) {
        return 0.0;
    }
    return 0.0;
}
