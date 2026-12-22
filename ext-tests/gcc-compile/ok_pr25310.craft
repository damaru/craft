// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr25310.c
// tags: portable c99 needs-cpp
// c-note: the __INT_MAX__ guard resolves true on this target. The
// c-note: function test is renamed test_f (test is reserved). bufend
// c-note: is bufptr + sizeof(buffer) - 1. The assignment in the while
// c-note: condition is sequenced in the body with a break. Pointer
// c-note: subtraction is cast through usize inside unsafe (TI-10).
extern "C" {
    fn f(buf: ptr c_char, n: i32) -> i32;
}
fn test_f() -> void {
    var buffer: [65536]c_char = [0, ..];
    var bufptr: ptr c_char = null;
    var bufend: ptr c_char = null;
    var bytes: i32 = 0;
    unsafe {
        bufptr = (&buffer[0]) as ptr c_char;
        var sz: usize = sizeof([65536]c_char);
        bufend = bufptr + (sz - (1 as usize));
    }
    while (true) {
        var diff: i32 = 0;
        unsafe {
            diff = ((bufend as usize) - (bufptr as usize)) as i32;
        }
        bytes = f(bufptr, diff);
        if (bytes <= 0) {
            break;
        }
        unsafe {
            bufptr = bufptr + (bytes as usize);
        }
    }
}
