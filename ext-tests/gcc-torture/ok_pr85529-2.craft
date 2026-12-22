// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr85529-2.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noipa)) dropped; foo's parameter is var
// c-note: because C assigns to it.
extern "C" {
    fn abort() -> void;
}
fn foo(var x: i32) -> i32 {
    x &= 63;
    x -= 50;
    x |= 1;
    if (x < 0) {
        return 1;
    }
    var y: i32 = x >> 2;
    if (x >= y) {
        return 1;
    }
    return 0;
}
fn main() -> i32 {
    for (var i: i32 = 0; i < 63; i += 1) {
        if (foo(i) != 1) {
            abort();
        }
    }
    return 0;
}
