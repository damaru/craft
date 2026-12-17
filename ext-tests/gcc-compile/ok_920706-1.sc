// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/920706-1.c
// tags: portable c89 gcc-ext
// c-note: implicit declarations normalised: g becomes an extern "C"
// c-note: declaration taking float*, and the array argument decays to
// c-note: (&o[0]) as ptr f32. The implicit-int return becomes f32
// c-note: (the C return value is *o).
extern "C" {
    fn g(p: ptr f32) -> i32;
}
fn f() -> f32 {
    var iarr: [2]f32 = [0.0, ..];
    var o: [1]f32 = [0.0];
    g((&o[0]) as ptr f32);
    return o[0];
}
