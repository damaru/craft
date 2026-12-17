// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr110252-2.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the asm(":"+r"(e)) statement only rewrites e with itself, so it
// c-note: is dropped; the ternary becomes an if expression with the bool
// c-note: shift test converted with as i32; __noipa__ dropped.
extern "C" {
    fn abort() -> void;
}
fn f() -> c_schar {
    return 0;
}
fn main() -> i32 {
    var g: i32 = (f() as i32) - 1;
    var e: i32 = if (g < 0) { 1 } else { ((g >> 6) != 0) as i32 };
    if (e != 1) {
        abort();
    }
    return 0;
}
