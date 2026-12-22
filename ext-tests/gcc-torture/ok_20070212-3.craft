// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20070212-3.c
// tags: portable c89 needs-libc gcc-ext
// c-note: struct foo is named Foo; all pointer field work and
// c-note: dereferences are inside unsafe.
struct Foo {
    i: i32,
    j: i32,
}
extern "C" {
    fn abort() -> void;
}
fn bar(k: ptr Foo, k2: i32, f: i32, f2: i32) -> i32 {
    var p: ptr i32 = null;
    var q: ptr i32 = null;
    var res: i32 = 0;
    unsafe {
        if (f != 0) {
            p = (&((*k).i)) as ptr i32;
        } else {
            p = (&((*k).j)) as ptr i32;
        }
        res = *p;
        (*k).i = 1;
        if (f2 != 0) {
            q = p;
        } else {
            q = (&k2) as ptr i32;
        }
        return res + (*q);
    }
}
fn main() -> i32 {
    var k: Foo = Foo { i: 0, j: 1 };
    if (bar((&k) as ptr Foo, 1, 1, 1) != 1) {
        abort();
    }
    return 0;
}
