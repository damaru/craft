// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/941101-1.c
// tags: portable c89 needs-libc
// c-note: var is a SafeC keyword, so the local var becomes vval.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f() -> i32 {
    var vval: i32 = 7;
    if ((vval / 7) == 1) {
        return vval / 7;
    }
    return 0;
}
fn main() -> i32 {
    if (f() != 1) {
        abort();
    }
    exit(0);
    return 0;
}
