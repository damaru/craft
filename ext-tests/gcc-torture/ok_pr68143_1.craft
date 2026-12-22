// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr68143_1.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: #define NULL 0 is resolved to the null pointer field
// c-note: value; struct stuff is renamed Stuff; x->g reads go
// c-note: through a local pointer copy in unsafe; the noinline
// c-note: attribute is dropped; __builtin_abort becomes abort.
extern "C" {
    fn abort() -> void;
}
struct Stuff { a: i32, b: i32, c: i32, d: i32, e: i32, f: ptr c_char, g: i32 }
fn bar_fn(x: ptr Stuff) -> void {
    var xp: ptr Stuff = x;
    unsafe {
        if ((*xp).g != 2) {
            abort();
        }
    }
}
fn main(argc: i32, argv: ptr ptr c_char) -> i32 {
    var x: Stuff = Stuff { a: 0, b: 0, c: 0, d: 0, e: 0, f: null, g: 0 };
    x.a = 100;
    x.d = 100;
    x.g = 2;
    bar_fn((&x) as ptr Stuff);
    return 0;
}
