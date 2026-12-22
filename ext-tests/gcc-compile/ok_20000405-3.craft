// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20000405-3.c
// tags: portable c89 gcc-ext
// c-note: struct foo is renamed foo_s (struct tags and values share one
// c-note: namespace with fn foo). The parameter named ptr is renamed p.
// c-note: __attribute__((aligned(32))) becomes pragma(align(32)).
pragma(align(32))
struct foo_s { entry: [40]ptr void }
fn foo(p: ptr foo_s, idx: i32, pointer: ptr void) -> i32 {
    unsafe {
        (*p).entry[idx as usize] = pointer;
    }
    return 0;
}
