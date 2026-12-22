// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr28651.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: the noinline attribute is dropped. INT_MAX is folded to
// c-note: 2147483647. main's unused argc/argv are dropped. The u + 4
// c-note: wrap is kept in c_uint and then cast to i32 as in C.
extern "C" {
    fn abort() -> void;
}
fn foo(u: c_uint) -> i32 {
    var w: c_uint = u + (4 as c_uint);
    if ((w as i32) < (u as i32)) {
        return 1;
    }
    return 0;
}
fn main() -> i32 {
    var u: c_uint = 2147483647 as c_uint;
    if (foo(u) == 0) {
        abort();
    }
    return 0;
}
