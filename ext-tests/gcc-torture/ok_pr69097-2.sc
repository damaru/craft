// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr69097-2.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noinline, noclone)) dropped;
// c-note: -__INT_MAX__ - 1 is spelled (0 - 2147483647) - 1.
extern "C" {
    fn abort() -> void;
}
fn f1(x: i32, y: i32) -> i32 {
    return x % y;
}
fn f2(x: i32, y: i32) -> i32 {
    return x % (0 - y);
}
fn f3(x: i32, y: i32) -> i32 {
    var z: i32 = 0 - y;
    return x % z;
}
fn main() -> i32 {
    var imin: i32 = (0 - 2147483647) - 1;
    if (f1(imin, 1) != 0 || f2(imin, 0 - 1) != 0 || f3(imin, 0 - 1) != 0) {
        abort();
    }
    return 0;
}
