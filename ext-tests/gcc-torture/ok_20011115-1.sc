// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20011115-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: #ifdef __OPTIMIZE__ resolved to the non-optimized branch returning
// c-note: 0 (the optimized branch references undefined_reference); static
// c-note: inline dropped; foo == foo is always true so bar returns 1.
extern "C" {
    fn exit(status: c_int) -> void;
}

fn foo() -> i32 {
    return 0;
}

fn bar() -> i32 {
    return 1;
}

fn main() -> i32 {
    exit(0);
    return 0;
}
