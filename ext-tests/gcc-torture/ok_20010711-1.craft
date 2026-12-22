// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20010711-1.c
// tags: portable c89 needs-libc
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}

fn foo(a: ptr i32) -> void {
}

fn main() -> i32 {
    var a: i32 = 0;
    if ((&a) as ptr i32) == null {
        abort();
    } else {
        foo((&a) as ptr i32);
        exit(0);
    }
    return 0;
}
