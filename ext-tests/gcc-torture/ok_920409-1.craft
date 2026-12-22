// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/920409-1.c
// tags: portable c89 needs-libc
// c-note: implicit-int x() and main() are normalized to typed i32
// c-note: functions; implicitly declared abort/exit become externs.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn x() -> i32 {
    var c1: c_schar = -1;
    return (c1 < 0) as i32;
}
fn main() -> i32 {
    if (x() != 1) {
        abort();
    }
    exit(0);
    return 0;
}
