// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20040317-3.c
// tags: portable c89 gcc-ext
// c-note: GNU nested function RequestData hoisted to file scope with
// c-note: the captured p and buffer passed explicitly as pointers.
// c-note: RequestData(0) passed a typed null pointer. Implicit-int
// c-note: I_wacom() normalized to -> void with typed params.
extern "C" {
    fn foo(buf: ptr c_char) -> void;
}
fn RequestData(cmd: ptr c_char, p: ptr ptr c_char, buf: ptr c_char) -> void {
    unsafe {
        *p = buf;
    }
    foo(buf);
}
fn I_wacom() -> void {
    var buffer: [50]c_char = [0, ..];
    var p: ptr c_char = null;
    var buf2: ptr c_char = (&buffer[0]) as ptr c_char;
    var np: ptr c_char = null;
    RequestData(np, (&p) as ptr ptr c_char, buf2);
}
