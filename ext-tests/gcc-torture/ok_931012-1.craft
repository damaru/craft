// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/931012-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: K&R f (int b, int c) and main () normalized to typed signatures.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(b: i32, c: i32) -> i32 {
    var r: i32 = b;
    if (r != 0 && r != 1 && c != 0) {
        r = 0;
    }
    return r;
}
fn main() -> i32 {
    if (!(f(1, 2) != 0)) {
        abort();
    }
    exit(0);
    return 0;
}
