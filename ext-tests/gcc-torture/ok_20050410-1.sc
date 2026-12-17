// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20050410-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the noinline attribute is dropped; the global s is renamed
// c-note: gs and read inside unsafe; the signed char cast is explicit.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
var gs: i32 = 200;
fn foo() -> i32 {
    unsafe {
        var sv: i32 = gs;
        return ((sv - 100) as c_schar) as i32 - 5;
    }
}
fn main() -> i32 {
    if (foo() != 95) {
        abort();
    }
    exit(0);
    return 0;
}
