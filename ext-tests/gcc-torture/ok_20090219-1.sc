// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20090219-1.c
// tags: portable c89 needs-libc
// c-note: Nested function bar (capturing f) is inlined into foo with e as a
// c-note: local; the only call passes all-zero arguments.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn foo() -> void {
    var f: i32 = 0;
    var e: i32 = 0;
    if (e != 0) {
        f = 1;
        abort();
    }
    return;
}
fn main() -> i32 {
    foo();
    exit(0);
    return 0;
}
