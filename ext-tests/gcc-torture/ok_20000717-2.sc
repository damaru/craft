// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000717-2.c
// tags: portable c99 needs-libc
// c-note: long long becomes c_longlong; the 4294967297 and 8589934591
// c-note: literals take c_longlong type from their comparison/parameter
// c-note: context (no suffixes in SafeC).
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn compare(foo: c_longlong) -> void {
    if (foo < 4294967297) {
        abort();
    }
}
fn main() -> i32 {
    compare(8589934591);
    exit(0);
    return 0;
}
