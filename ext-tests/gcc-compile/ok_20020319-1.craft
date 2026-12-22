// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20020319-1.c
// tags: portable c89
// c-note: the octal string escapes "\037\213" are spelled as the hex
// c-note: escapes "\x1f\x8b" in a named str const. The extern array
// c-note: outbuf[] becomes a var global [1]c_uchar; outcnt becomes a
// c-note: var global. outcnt++ is sequenced as read then increment in
// c-note: unsafe; the flush test is outside unsafe.
const chunk: str = "\x1f\x8b";
var outbuf: [1]c_uchar = [0];
var outcnt: c_uint = 0;
extern "C" {
    fn flush_outbuf() -> void;
}
fn zip() -> i32 {
    var idx: c_uint = 0;
    unsafe {
        outcnt = 0 as c_uint;
        idx = outcnt;
        outcnt = outcnt + (1 as c_uint);
        outbuf[idx as usize] = chunk[0] as c_uchar;
    }
    var oc1: c_uint = 0;
    unsafe {
        oc1 = outcnt;
    }
    if (oc1 == (16384 as c_uint)) {
        flush_outbuf();
    }
    unsafe {
        idx = outcnt;
        outcnt = outcnt + (1 as c_uint);
        outbuf[idx as usize] = chunk[1] as c_uchar;
    }
    var oc2: c_uint = 0;
    unsafe {
        oc2 = outcnt;
    }
    if (oc2 == (16384 as c_uint)) {
        flush_outbuf();
    }
    return 0;
}
