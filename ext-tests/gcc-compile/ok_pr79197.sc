// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr79197.c
// tags: portable c89 gcc-ext
// c-note: __builtin_memcpy(a, x, sizeof(float)) copies exactly one
// c-note: float and is spelled as the dereference assignment *a = *x;
// c-note: the return of *a is read into a temp and converted to
// c-note: c_ulong as in C. The global b is unused by the body.
var b: c_ulong = 0 as c_ulong;
fn foo(a: ptr f32, x: ptr f32) -> c_ulong {
    unsafe {
        *a = *x;
        var r: f32 = *a;
        return (r as c_ulong);
    }
}
