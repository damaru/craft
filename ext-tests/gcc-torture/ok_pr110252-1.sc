// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr110252-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: nested ternaries become sequenced if returns; the bool (i != 0) is
// c-note: converted with as i32; __noipa__ dropped.
extern "C" {
    fn abort() -> void;
}
fn g(mn: i32) -> i32 {
    if (mn < 0) {
        return 1;
    }
    if (mn < 1) {
        return mn;
    }
    return 1;
}
fn main() -> i32 {
    for (var i: i32 = 0 - 100; i <= 100; i += 1) {
        var t: i32 = g(i);
        var ev: i32 = (i != 0) as i32;
        if (t != ev) {
            abort();
        }
    }
    return 0;
}
