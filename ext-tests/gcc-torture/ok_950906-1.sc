// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/950906-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: The GNU statement expression ({ i--; }) is sequenced
// c-note: explicitly: old is the value of i--, then i is decremented,
// c-note: and the loop continues while old != 0.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn g(i: i32) -> void {
    var _i: i32 = i;
}
fn f(var i: i32) -> void {
    g(0);
    while (true) {
        var old: i32 = i;
        i -= 1;
        if (old == 0) {
            break;
        }
        g(0);
    }
}
fn main() -> i32 {
    f(10);
    exit(0);
    return 0;
}
