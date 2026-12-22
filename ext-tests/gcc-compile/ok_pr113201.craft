// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr113201.c
// tags: portable c89 gcc-ext
// c-note: The returns_twice attribute on foo is dropped; foo/bar are
// c-note: extern "C" declarations. while (--x) is sequenced.
extern "C" {
    fn foo() -> void;
    fn bar() -> void;
}
fn baz() -> i32 {
    var x: i32 = 42;
    foo();
    while (true) {
        x -= 1;
        if (x == 0) {
            break;
        }
    }
    bar();
    return x;
}
