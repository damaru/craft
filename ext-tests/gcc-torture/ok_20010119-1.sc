// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20010119-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: __OPTIMIZE__ is not defined in the check configuration, so the
// c-note: #else branch is kept: plain foo(a,b). The #ifdef branch (extern
// c-note: inline foo using __builtin_constant_p, undef/bar/baz) is dropped.
extern "C" {
    fn exit(code: i32) -> void;
}
fn foo(a: i32, b: i32) -> void {
}
fn main() -> i32 {
    foo(10, 100);
    exit(0);
    return 0;
}
