// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20040520-1.c
// tags: portable c89 needs-libc
// c-note: the nested function bar capturing foo becomes a file-scope fn
// c-note: taking foo as a parameter (SafeC has no nested functions).
extern "C" {
    fn abort() -> void;
}
fn bar(fv: i32) -> i32 {
    var baz: i32 = 0;
    if (fv != 45) {
        baz = fv;
    }
    return baz;
}
fn main() -> i32 {
    var foo: i32 = 1;
    if (bar(foo) == 0) {
        abort();
    }
    return 0;
}
