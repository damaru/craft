// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr71112.c
// tags: portable c89 needs-cpp
// c-note: extern int dbs[100] has no extern-data form (TI-43), so dbs is a
// c-note: defined var global. Its address is taken inside unsafe into a
// c-note: typed local passed to the extern C f. The dg -fpie option has no
// c-note: check-mode effect and is dropped.
extern "C" {
    fn f(p: ptr i32) -> void;
}
var dbs: [100]i32 = [0, ..];
fn nscd_init() -> i32 {
    var p: ptr i32 = null;
    unsafe {
        p = (&dbs[0]) as ptr i32;
    }
    f(p);
    return 0;
}
