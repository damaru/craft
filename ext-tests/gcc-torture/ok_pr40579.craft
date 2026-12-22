// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr40579.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __INT_MAX__ folds to 2147483647 (x starts at -INT_MAX+3);
// c-note: itos returns a null ptr c_char; __attribute__((noinline))
// c-note: is dropped. The --x decrement is sequenced before the call.
extern "C" {
    fn abort() -> void;
}
fn itos(num: i32) -> ptr c_char {
    return null;
}
fn foo(i: i32, x: ptr const c_char) -> void {
    if (i >= 4) {
        abort();
    }
}
fn main() -> i32 {
    var x: i32 = (0 - 2147483647) + 3;
    for (var i: i32 = 0; i < 4; i += 1) {
        x -= 1;
        var p: ptr c_char = itos(x);
        foo(i, p as ptr const c_char);
    }
    return 0;
}
