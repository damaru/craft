// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/930929-1.c
// tags: portable c89 needs-libc
// c-note: K&R sub1..sub4 parameters normalized to typed (i32) params.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn sub1(i: i32) -> i32 {
    return i - (5 - i);
}
fn sub2(i: i32) -> i32 {
    return i + (5 + i);
}
fn sub3(i: i32) -> i32 {
    return i - (5 + i);
}
fn sub4(i: i32) -> i32 {
    return i + (5 - i);
}
fn main() -> i32 {
    if (sub1(20) != 35) {
        abort();
    }
    if (sub2(20) != 45) {
        abort();
    }
    if (sub3(20) != 0 - 5) {
        abort();
    }
    if (sub4(20) != 5) {
        abort();
    }
    exit(0);
    return 0;
}
