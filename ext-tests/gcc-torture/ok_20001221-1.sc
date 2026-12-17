// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20001221-1.c
// tags: portable c99 needs-libc
// c-note: unsigned long long a is zero-initialised in SafeC. The assignment
// c-note: inside !(a = 0xfedcba9876543210ULL) is sequenced before testing
// c-note: a == 0; the large hex literal takes c_ulonglong through context.
extern "C" {
    fn abort() -> void;
    fn exit(code: i32) -> void;
}
fn main() -> i32 {
    var a: c_ulonglong = 0;
    a = 0xfedcba9876543210;
    if (a == 0) {
        abort();
    }
    exit(0);
    return 0;
}
