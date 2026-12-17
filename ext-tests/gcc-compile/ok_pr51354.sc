// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr51354.c
// tags: portable c89 gcc-ext
// c-note: typedef int __attribute__((aligned(32))) ai becomes
// c-note: pragma(align(32)) on a type alias. __builtin_alloca(x)
// c-note: is replaced by a local whose address is passed (its
// c-note: lifetime covers the call). The unused extern abort
// c-note: declaration is dropped.
pragma(align(32))
type ai = i32;
extern "C" {
    fn foo(a: ptr i32, b: ptr ai) -> void;
}
fn bar(x: i32) -> i32 {
    if (x == 12346) {
        return 24;
    }
    var iloc: ai = 0;
    var buf: i32 = 0;
    foo((&buf) as ptr i32, (&iloc) as ptr ai);
    return 128;
}
