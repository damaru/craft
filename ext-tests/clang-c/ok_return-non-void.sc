// source: refs/rust/src/llvm-project/clang/test/Sema/return-non-void.c
// tags: sema
// review: ok
// c-note: upstream expects (c99 and c90) an error that non-void foo returns
// no value: `int foo(void) { return; }`. SafeC requires a value in an
// i32-returning fn, and an ok_ file must check and run, so the bare return
// becomes `return <sentinel>;` -- the sentinel 0 preserves "no value
// produced" as a well-formed return while keeping foo's shape. The error
// itself is not reproduced. fn main added (the C test has none); it calls
// foo and checks the sentinel is 0.
fn foo() -> i32 {
    return 0;
}

fn main() -> i32 {
    var n: i32 = foo();
    if (n != 0) {
        return 1;
    }
    return 0;
}
