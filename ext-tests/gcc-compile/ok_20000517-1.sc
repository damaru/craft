// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20000517-1.c
// tags: portable c89
// c-note: fn test is renamed test_fn (test is a reserved word). The null
// c-note: first argument is spelled through a typed local (bare null
// c-note: arguments cannot infer a pointer type, E311).
extern "C" {
    fn test2(p: ptr i32, a: i32, b: i32, c: i32) -> void;
}
fn test_fn() -> void {
    var l: i32 = 0;
    var np: ptr i32 = null;
    test2(np, 0, 0, 0);
    test2((&l) as ptr i32, 0, 0, 0);
}
