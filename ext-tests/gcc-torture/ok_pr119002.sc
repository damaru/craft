// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ieee/pr119002.c
// tags: portable c99 needs-libc gcc-ext
// c-note: __builtin_nanf("") becomes the quiet NaN (0.0 / 0.0) as f32; the
// c-note: bool comparisons convert to c_uint with as; noipa dropped.
extern "C" {
    fn abort() -> void;
}
fn foo(x: ptr void, y: f32, z: f32) -> c_uint {
    var c: f32 = y;
    var d: f32 = z;
    var a: c_uint = ((c < d) as c_uint);
    d = y;
    var e: f32 = z;
    var b: c_uint = ((d >= e) as c_uint);
    a = a | b;
    return a;
}
fn main() -> i32 {
    var nanv: f32 = (0.0 / 0.0) as f32;
    if (foo(null, 0.0 as f32, nanv) != (0 as c_uint)) {
        abort();
    }
    return 0;
}
