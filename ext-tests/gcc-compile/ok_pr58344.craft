// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr58344.c
// tags: portable c89
// c-note: static is dropped. The global a array is read inside
// c-note: unsafe into a local before the call. The bar prototype
// c-note: becomes an extern "C" declaration.
struct U {
}
var a: [1]U = [U { }];
extern "C" {
    fn bar(u: U) -> void;
}
fn foo() -> void {
    var av: U = U { };
    unsafe {
        av = a[0];
    }
    bar(av);
}
