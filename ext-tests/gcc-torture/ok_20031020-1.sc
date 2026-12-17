// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20031020-1.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: LONG_MIN is built as a u64 bit pattern cast to c_long (the
// c-note: literal would exceed the checked range); noinline dropped.
extern "C" {
    fn abort() -> void;
}
fn foo(x: c_long) -> void {
    if (x >= (1024 as c_long)) {
        abort();
    }
}
fn main() -> i32 {
    var lmbits: u64 = 1 << 63;
    var lm: c_long = lmbits as c_long;
    foo(lm);
    foo(lm + (10000 as c_long));
    return 0;
}
