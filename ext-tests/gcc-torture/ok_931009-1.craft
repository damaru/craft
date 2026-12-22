// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/931009-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: K&R declarations normalized: g's int *out, size, lo, hi become
// c-note: typed params; f and main get i32 return types. out[j] is written
// c-note: as a dereference plus pointer increment inside unsafe.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn g(var out: ptr i32, size: i32, lo: i32, hi: i32) -> void {
    var j: i32 = 0;
    for (j = 0; j < size; j += 1) {
        unsafe {
            *out = j * (hi - lo);
            out = out + 1;
        }
    }
}
fn f() -> void {
    var a: [2]i32 = [0, 0];
    g((&a[0]) as ptr i32, 2, 0, 1);
    if (a[0] != 0 || a[1] != 1) {
        abort();
    }
}
fn main() -> i32 {
    f();
    exit(0);
    return 0;
}
