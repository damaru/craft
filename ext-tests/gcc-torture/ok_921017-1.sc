// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/921017-1.c
// tags: portable c99 gcc-ext needs-libc
// c-note: The nested capturing helper g is inlined (it only reads
// c-note: a[1]); the VLA int a[n] is spelled as concrete [2]i32,
// c-note: the only size f is called with. The trampoline
// c-note: requirement is dropped.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}

fn f(n: i32) -> i32 {
    var a: [2]i32 = [0, ..];
    a[1] = 4711;
    return a[1];
}
fn main() -> i32 {
    if (f(2) != 4711) { abort(); }
    exit(0);
    return 0;
}
