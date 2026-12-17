// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr46034.c
// tags: portable c89 gcc-ext
// c-note: __builtin_abs is rewritten as an explicit sign fixup
// c-note: (incidental builtin). y is a var parameter because the loop
// c-note: assigns to it.
extern "C" {
    fn bar(x: c_int) -> void;
}
fn foo(x: i32, var y: i32) -> void {
    for (var i: i32 = 0; i < x; i += 1) {
        var ay: i32 = y;
        if (ay < 0) {
            ay = 0 - ay;
        }
        y = ay;
        bar((y / 2) as c_int);
    }
}
