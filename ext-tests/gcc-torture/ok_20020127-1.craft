// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20020127-1.c
// tags: portable c89 needs-libc
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}

fn foo(n: c_ulong) -> c_ulong {
    return ((~n) >> (3 as c_ulong)) & (1 as c_ulong);
}

fn main() -> i32 {
    if foo(((1 as i32) << (3 as i32)) as c_ulong) != (0 as c_ulong) {
        abort();
    }
    if foo(0 as c_ulong) != (1 as c_ulong) {
        abort();
    }
    exit(0);
    return 0;
}
