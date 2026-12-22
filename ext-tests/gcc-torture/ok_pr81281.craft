// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr81281.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __INT_MAX__ resolved to 2147483647; __builtin_unreachable
// c-note: branches dropped (the tested a makes a - (1U + __INT_MAX__)
// c-note: equal to 0, so they are never taken) and the dead q assignment
// c-note: is dropped; unsigned arithmetic is done in c_uint and cast to
// c-note: i32 for the differences, as in C.
extern "C" {
    fn abort() -> void;
}
fn foo(p: c_uint, a: c_uint, b: c_uint) -> void {
    var dc: c_uint = p + b;
    var cc: c_uint = p + a;
    var di: i32 = dc as i32;
    var ci: i32 = cc as i32;
    if (ci - di != 2147483647) {
        abort();
    }
}
fn bar(p: c_uint, a: c_uint) -> void {
    var cc: i32 = p as i32;
    var dc: i32 = (p + a) as i32;
    if (cc - dc != (0 - 2147483647 - 1)) {
        abort();
    }
}
fn main() -> i32 {
    var imaxu: u32 = 2147483647 as u32;
    var aarg: c_uint = (imaxu as c_uint) + (1 as c_uint);
    var allu: c_uint = (0 as c_uint) - (1 as c_uint);
    foo(allu, aarg, 1 as c_uint);
    bar(allu, aarg);
    return 0;
}
