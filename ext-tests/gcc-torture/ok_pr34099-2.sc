// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr34099-2.c
// tags: portable c89 needs-libc
// c-note: the uninitialized C locals x are zero-initialized as
// c-note: SafeC requires an initializer; the calls in main pass
// c-note: arguments for which all four results are 0 either way.
extern "C" {
    fn abort() -> void;
}
fn test1(b: i32, c: i32) -> i32 {
    var x: c_char = 0 as c_char;
    if (b != 0) {
        return (x as i32) / c;
    }
    return 1;
}
fn test2(b: i32, c: i32) -> i32 {
    var x: i32 = 0;
    if (b != 0) {
        return x * c;
    }
    return 1;
}
fn test3(b: i32, c: i32) -> i32 {
    var x: i32 = 0;
    if (b != 0) {
        return x % c;
    }
    return 1;
}
fn test4(b: i32, c: i32) -> i32 {
    var x: c_char = 0 as c_char;
    if (b != 0) {
        if ((x as i32) == c) {
            return 1;
        }
        return 0;
    }
    return 1;
}
fn main() -> i32 {
    if (test1(1, 1000) != 0) {
        abort();
    }
    if (test2(1, 0) != 0) {
        abort();
    }
    if (test3(1, 1) != 0) {
        abort();
    }
    if (test4(1, 1000) != 0) {
        abort();
    }
    return 0;
}
