// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/990106-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: K&R/implicit-int foo and main are normalized to typed fns;
// c-note: (*bufp++ = ...) is sequenced as store the selected char then
// c-note: increment bufp, in unsafe; abort/exit were implicitly declared
// c-note: in C and become externs.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn foo(var bufp: ptr c_char) -> i32 {
    var x: i32 = 80;
    var v: c_char = 0 as c_char;
    if (x != 0) {
        v = 'a' as c_char;
    } else {
        v = 'b' as c_char;
    }
    unsafe {
        *bufp = v;
        bufp = bufp + 1;
    }
    return v as i32;
}
fn main() -> i32 {
    var x: c_char = 0;
    if (foo((&x) as ptr c_char) != ('a' as c_char) as i32) {
        abort();
    }
    exit(0);
    return 0;
}
