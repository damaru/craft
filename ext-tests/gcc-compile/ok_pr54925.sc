// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr54925.c
// tags: portable c89 needs-libc
// c-note: the extern int bar becomes a defined var global (TI-43)
// c-note: and the bodiless foo prototype an extern "C" declaration.
// c-note: nr_memcpy is defined before its use (no forward
// c-note: prototypes in SafeC). &bar is taken inside unsafe.
var bar: i32 = 0;
extern "C" {
    fn foo(p: ptr i32) -> void;
}
fn nr_memcpy(to: ptr c_uchar, from: ptr c_uchar, var len: c_ushort) -> ptr c_uchar {
    var p: ptr c_uchar = to;
    var top: ptr c_uchar = to;
    var frp: ptr c_uchar = from;
    unsafe {
        while (len > (0 as c_ushort)) {
            len = len - (1 as c_ushort);
            *top = *frp;
            top = top + 1;
            frp = frp + 1;
        }
    }
    return p;
}
fn baz(buf: ptr c_char, len: c_ushort) -> void {
    var data: [10]c_uchar = [0, ..];
    if (len == (0 as c_ushort)) {
        return;
    }
    var bp: ptr c_uchar = null;
    unsafe {
        bp = buf as ptr c_uchar;
    }
    var r: ptr c_uchar = nr_memcpy((&data[0]) as ptr c_uchar, bp, len);
    unsafe {
        foo((&bar) as ptr i32);
    }
}
