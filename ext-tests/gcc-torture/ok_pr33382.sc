// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr33382.c
// tags: portable c89 needs-libc
// c-note: the flexible array member j[] is concretized to [4]i32,
// c-note: the size used by the initializer { 2, 0, 2, 3 }. The
// c-note: file-scope var x is accessed inside unsafe.
extern "C" {
    fn abort() -> void;
}
struct Foo {
    i: i32,
    j: [4]i32
}
var x: Foo = Foo { i: 1, j: [2, 0, 2, 3] };
fn foo() -> i32 {
    var rv: i32 = 0;
    unsafe {
        x.j[0 as usize] = 1;
        rv = x.j[1 as usize];
    }
    return rv;
}
fn main() -> i32 {
    if (foo() != 0) {
        abort();
    }
    return 0;
}
