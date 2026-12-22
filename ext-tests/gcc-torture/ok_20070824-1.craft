// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20070824-1.c
// tags: portable c99 needs-libc gcc-ext
// c-note: __builtin_alloca is replaced by a plain local struct S whose
// c-note: address plays the allocated node's role (it outlives the use);
// c-note: the for loop walking *p is a while loop; all pointer work is
// c-note: inside unsafe.
struct S {
    a: ptr S,
    b: i32,
}
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    var s: ptr S = null;
    var nv: S = S { a: null, b: 0 };
    unsafe {
        var p: ptr ptr S = (&s) as ptr ptr S;
        while ((*p) != null) {
            p = (&((**p).a)) as ptr ptr S;
        }
        var n: ptr S = (&nv) as ptr S;
        (*n).a = *p;
        (*n).b = 1;
        *p = n;
        if (s == null) {
            abort();
        }
    }
    return 0;
}
