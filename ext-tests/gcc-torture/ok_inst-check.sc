// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/inst-check.c
// tags: portable c89 needs-libc needs-cpp
// c-note: The K&R/implicit-int definitions are normalized to typed SafeC
// c-note: signatures; the unused stdarg.h include is dropped.
extern "C" {
    fn exit(status: c_int) -> void;
}
fn f(m: i32) -> i32 {
    var s: i32 = 0;
    for (var i: i32 = 0; i < m; i += 1) {
        s += i;
    }
    return s;
}
fn main() -> i32 {
    exit(0);
    return 0;
}
