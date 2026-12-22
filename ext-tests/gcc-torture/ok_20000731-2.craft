// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000731-2.c
// tags: portable c89 needs-libc
// c-note: ++j and i *= 2 are statements; the loop condition is unchanged.
extern "C" {
    fn abort() -> void;
    fn exit(code: i32) -> void;
}
fn main() -> i32 {
    var i: i32 = 1;
    var j: i32 = 0;
    while (i != 1024 || j <= 0) {
        i *= 2;
        j += 1;
    }
    if (j != 10) {
        abort();
    }
    exit(0);
    return 0;
}
