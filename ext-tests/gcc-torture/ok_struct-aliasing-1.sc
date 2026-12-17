// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/struct-aliasing-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noinline)) is dropped. The struct S* is
// c-note: reinterpreted to ptr i32 through the float field address;
// c-note: ptr params are copied to locals so dereference writes are
// c-note: inside unsafe (params are immutable bindings).
struct S { f: f32 }
extern "C" {
    fn abort() -> void;
}
fn foo(r: ptr i32, p: ptr S) -> i32 {
    var rp: ptr i32 = r;
    var pp: ptr S = p;
    var q: ptr i32 = null;
    var i: i32 = 0;
    unsafe {
        q = ((&(*pp).f) as ptr i32);
        i = *q;
        *rp = 0;
        return i + *q;
    }
}
fn main() -> i32 {
    var i: i32 = 1;
    unsafe {
        if (foo((&i) as ptr i32, ((&i) as ptr S)) != 1) {
            abort();
        }
    }
    return 0;
}
