// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/switch-1.c
// tags: portable c89
// c-note: the bodiless void g(); declaration is an extern "C"
// c-note: declaration; switch becomes match.
const struct_test: [1]i32 = [1];
extern "C" {
    fn g() -> void;
}
fn f() -> void {
    match (struct_test[0 as usize]) {
        1 => { g(); }
        default => { }
    }
}
