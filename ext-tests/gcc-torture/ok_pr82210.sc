// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr82210.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the VLA struct is concretised to the size actually used (15,
// c-note: passed by main) and the function-local structs move to file
// c-note: scope; __attribute__((aligned(16))) is dropped (field layout
// c-note: is not observed, only values through the fields).
struct T { c: c_short }
struct S { a: [15]T, b: [15]i32 }
extern "C" {
    fn abort() -> void;
}
fn foo(size: i32) -> void {
    var s: S = S { a: [T { c: 0 as c_short }, ..], b: [0, ..] };
    var i1: i32 = 0;
    while (i1 < size) {
        s.a[i1].c = 4660 as c_short;
        i1 += 1;
    }
    i1 = 0;
    while (i1 < size) {
        s.b[i1] = 0;
        i1 += 1;
    }
    i1 = 0;
    while (i1 < size) {
        if (s.a[i1].c != 4660 as c_short || s.b[i1] != 0) {
            abort();
        }
        i1 += 1;
    }
}
fn main() -> i32 {
    foo(15);
    return 0;
}
