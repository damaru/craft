// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/991127-1.c
// tags: portable c89
// c-note: *buf++ is sequenced explicitly inside unsafe; buf is a
// c-note: var parameter because the body steps it. bar is void in C
// c-note: falloff only, so the signature is -> void.
extern "C" {
    fn foo(p: ptr i32) -> void;
}
fn bar(var buf: ptr c_char) -> void {
    var a: i32 = 0;
    foo((&a) as ptr i32);
    while (a > 0) {
        unsafe {
            *buf = '0' as c_char;
            buf = buf + 1;
        }
        a -= 1;
    }
}
