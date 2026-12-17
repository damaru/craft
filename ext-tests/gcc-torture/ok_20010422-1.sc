// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20010422-1.c
// tags: portable c89 needs-libc
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}

fn foo(x: c_uint) -> c_uint {
    if x < (5 as c_uint) {
        return 4 as c_uint;
    } else {
        return 8 as c_uint;
    }
}

fn main() -> i32 {
    if foo(8 as c_uint) != (8 as c_uint) {
        abort();
    }
    exit(0);
    return 0;
}
