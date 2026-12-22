// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/920501-7.c
// tags: portable c89 gcc-ext needs-cpp needs-libc
// c-note: STACK_SIZE is undefined, so DEPTH is 1000. The nested GNU
// c-note: function y (and its __label__ goto to xlab when the count reaches
// c-note: 0) does nothing but count down before x returns a; rewritten as
// c-note: a plain countdown loop in x.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}

fn x(a: i32) -> i32 {
    var k: i32 = a;
    while (k != 0) { k -= 1; }
    return a;
}
fn main() -> i32 {
    if (x(1000) != 1000) { abort(); }
    exit(0);
    return 0;
}
