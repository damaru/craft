// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr32606.c
// tags: portable c89
// c-note: the widep_in1 label/goto loop is rewritten as a while
// c-note: loop over the same condition (the label sits directly
// c-note: before the if). inb(tmport) takes int via as i32;
// c_uint port arithmetic uses (N as c_uint) literals.
extern "C" {
    fn inb(port: i32) -> i32;
}
fn is870(wkport: c_uint, j: c_uchar) -> void {
    var tmport: c_uint = 0;
    var i: c_uchar = 0;
    while (i < (16 as c_uchar)) {
        tmport = wkport + (0x18 as c_uint);
        tmport = tmport + (0x07 as c_uint);
        while (true) {
            var v: i32 = inb(tmport as i32);
            if ((v & 0x80) != 0) {
                break;
            }
            var v2: i32 = inb(tmport as i32);
            if ((v2 & 0x01) != 0) {
                tmport = tmport - (0x06 as c_uint);
                tmport = tmport + (0x06 as c_uint);
            }
        }
        tmport = wkport + (0x14 as c_uint);
        tmport = tmport + (0x04 as c_uint);
        tmport = tmport + (0x07 as c_uint);
        while ((j & (0x01 as c_uchar)) != (0 as c_uchar)) {
            tmport = tmport - (0x06 as c_uint);
            tmport = tmport + (0x06 as c_uint);
        }
        while (true) {
            var v3: i32 = inb(tmport as i32);
            if ((v3 & 0x80) != 0) {
                break;
            }
        }
        i = i + (1 as c_uchar);
    }
}
