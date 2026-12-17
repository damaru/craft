// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20030105-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noinline)) dropped; sizeof(a)/sizeof(*a) is the
// c-note: known array length 8 (sizeof(expr) has no SafeC form).
extern "C" {
    fn abort() diverges;
    fn exit(status: c_int) -> void;
}
fn foo() -> i32 {
    var a: [8]i32 = [0, 1, 2, 3, 4, 5, 6, 7];
    var sum: i32 = 0;
    for (var i: i32 = 0; i < 8; i += 1) {
        sum += a[i];
    }
    return sum;
}
fn main() -> i32 {
    if (foo() != 28) {
        abort();
    }
    exit(0);
    return 0;
}
