// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20010206-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: #line directives dropped (they only affect diagnostics).
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}

fn foo() -> i32 {
    var i: i32 = 0;
    if false {
        i = 1;
    } else {
        i = 26;
    }
    return i;
}

fn main() -> i32 {
    if foo() != 26 {
        abort();
    }
    exit(0);
    return 0;
}
