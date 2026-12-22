// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20060208-1.c
// tags: portable c89 needs-cpp
// c-note: __SIZE_TYPE__ size_t becomes usize. The const
// c-note: function-pointer global becomes a var (const function
// c-note: pointers have no compile-time value, E511). The fn
// c-note: named test is renamed test_fn (test is reserved).
extern "C" {
    fn malloc(n: usize) -> ptr void;
}
var foo: (usize) -> ptr void = malloc;
fn test_fn() -> ptr void {
    unsafe {
        return foo(3 as usize);
    }
}
