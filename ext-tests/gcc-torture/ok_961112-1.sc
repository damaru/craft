// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/961112-1.c
// tags: portable c89 needs-libc
// c-note: K&R/implicit-int definitions normalized to a typed param
// c-note: and i32 returns. abort/exit are declared in an extern
// c-note: block (the C file relies on -fpermissive).
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(x: i32) -> i32 {
    if (x != 0 || x == 0) {
        return 0;
    }
    return 1;
}
fn main() -> i32 {
    if (f(3) != 0) {
        abort();
    }
    exit(0);
    return 0;
}
