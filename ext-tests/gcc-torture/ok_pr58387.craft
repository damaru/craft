// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr58387.c
// tags: portable c89 needs-libc
// c-note: the ternary becomes an if expression. The var global a
// c-note: is read in unsafe into a local.
extern "C" {
    fn abort() -> void;
}
var a: i32 = -1;
fn main() -> i32 {
    var av: i32 = 0;
    unsafe {
        av = a;
    }
    var b: i32 = if (av == 0) { 0 } else { -av };
    if (b < 1) {
        abort();
    }
    return 0;
}
