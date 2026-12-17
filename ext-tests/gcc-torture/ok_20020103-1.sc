// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20020103-1.c
// tags: portable c89 needs-libc
// c-note: 0xffff0000 is built as (0xffff << 16) because integer literals
// c-note: above i32 range are rejected by the checker.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
const LOW: c_ulong = 0xffff as c_ulong;
const HIGH: c_ulong = (0xffff as c_ulong) << (16 as c_ulong);

fn foo(a: c_ulong) -> c_ulong {
    return a ^ LOW;
}

fn bar(a: c_ulong) -> c_ulong {
    return a ^ HIGH;
}

fn main() -> i32 {
    if foo(0 as c_ulong) != LOW {
        abort();
    }
    if bar(0 as c_ulong) != HIGH {
        abort();
    }
    exit(0);
    return 0;
}
