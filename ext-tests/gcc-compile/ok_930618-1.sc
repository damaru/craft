// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/930618-1.c
// tags: portable c89
// c-note: K&R definition normalised (s is i32); the implicit-int return
// c-note: is i32. Each !g(s) is spelled (g(s) == 0) as i32, with g
// c-note: declared extern (i32 argument and return).
extern "C" {
    fn g(x: i32) -> i32;
}
fn f(s: i32) -> i32 {
    var r: i32 = ((g(s) == 0) as i32) |
        ((g(s) == 0) as i32) |
        ((g(s) == 0) as i32) |
        ((g(s) == 0) as i32) |
        ((g(s) == 0) as i32) |
        ((g(s) == 0) as i32) |
        ((g(s) == 0) as i32) |
        ((g(s) == 0) as i32) |
        ((g(s) == 0) as i32) |
        ((g(s) == 0) as i32) |
        ((g(s) == 0) as i32) |
        ((g(s) == 0) as i32) |
        ((g(s) == 0) as i32) |
        ((g(s) == 0) as i32) |
        ((g(s) == 0) as i32) |
        ((g(s) == 0) as i32) |
        ((g(s) == 0) as i32) |
        ((g(s) == 0) as i32) |
        ((g(s) == 0) as i32);
    return r;
}
