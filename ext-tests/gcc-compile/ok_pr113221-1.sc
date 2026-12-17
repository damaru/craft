// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr113221-1.c
// tags: portable c89 gcc-ext
// c-note: (size_t)bar is taken as ((&bar) as ptr void) as usize inside
// c-note: unsafe; *b++ is sequenced store-then-increment. bar is an
// c-note: extern "C" declaration.
extern "C" {
    fn bar() -> void;
}
fn foo(var b: ptr i32) -> void {
    while (true) {
        var v: usize = 0;
        unsafe {
            v = ((&bar) as ptr void) as usize;
            *b = v as i32;
            b = b + 1;
        }
    }
}
