// source: refs/c-testsuite/tests/single-exec/00191.c
// tags: portable c89 needs-libc needs-cpp
// review: ok
// run: it's all good
// c-note: the loop body's int b = a is kept as a local var; it is unused,
// as in C; a++ is a += 1
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn main() -> i32 { unsafe {
    var a: i32 = 0;
    for (a = 0; a < 2; a += 1) {
        var b: i32 = a;
    }
    var r: c_int = printf("it's all good\n");
    return 0;
} }
