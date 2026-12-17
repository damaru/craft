// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr21331.c
// tags: portable c89 needs-libc
// c-note: unsigned long is c_ulong; the -1 returned by bar converts to
// c_ulong by an explicit as cast, and the comparison against -1 in
// c_ulong is spelled against ((-1 as i32) as c_ulong).
extern "C" {
    fn abort() -> void;
}
fn bar() -> i32 {
    return -1;
}
fn foo() -> c_ulong {
    var retval: c_ulong = bar() as c_ulong;
    if (retval == ((-1 as i32) as c_ulong)) { return 0; }
    return 3;
}
fn main() -> i32 {
    if (foo() != 0) { abort(); }
    return 0;
}
