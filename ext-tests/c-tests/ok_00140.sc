// source: refs/c-testsuite/tests/single-exec/00140.c
// tags: portable c89
// review: ok
// c-note: the uninitialised struct f is zero-filled and the chain
// f.i = f.j = 1 is split into two assignments; p->i is written (*p).i;
// SafeC run-time functions cannot be variadic (Q40), so f1 drops the C
// ... and the second call drops the extra arguments 1, f, &f, which f1
// never reads (it has no va_arg)
struct foo { i: i32, j: i32, k: i32, p: ptr c_char, v: f32 }
fn f1(f: foo, p: ptr foo, n: i32) -> i32 { unsafe {
    if (f.i != (*p).i) {
        return 0;
    }
    return (*p).j + n;
} }
fn main() -> i32 {
    var f: foo = foo { i: 0, j: 0 };
    f.i = 1;
    f.j = 1;
    f1(f, (&f) as ptr foo, 2);
    f1(f, (&f) as ptr foo, 2);
    return 0;
}
