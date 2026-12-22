// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20020706-2.c
// tags: portable c89
// c-note: FUNC_P is a type alias for the function type; post/pre-increment
// c-note: and decrement used as values are sequenced explicitly; id is a
// c-note: var parameter because the body assigns to it.
type func_p = (ptr void, ptr c_uchar, c_ushort) -> c_ushort;
fn crashIt(var id: i32, func: func_p, funcparm: ptr c_uchar) -> void {
    var buff: [5]c_uchar = [0, 0, 0, 0, 0];
    var reverse: [4]c_uchar = [0, 0, 0, 0];
    var bp: ptr c_uchar = (&buff[0]) as ptr c_uchar;
    var rp: ptr c_uchar = (&reverse[0]) as ptr c_uchar;
    var count: c_ushort = 0;
    var cnt: c_ushort = 0;
    while (id > 0) {
        unsafe {
            *rp = (id & 127) as c_uchar;
            rp = rp + 1;
        }
        id = id >> 7;
        count = count + (1 as c_ushort);
    }
    cnt = count + (1 as c_ushort);
    while (true) {
        var old: c_ushort = count;
        count = count - (1 as c_ushort);
        if (old > (1 as c_ushort)) {
            unsafe {
                rp = rp - 1;
                *bp = (*rp) | (128 as c_uchar);
                bp = bp + 1;
            }
        } else {
            break;
        }
    }
    unsafe {
        rp = rp - 1;
        *bp = *rp;
        bp = bp + 1;
    }
    var fp1: ptr void = null;
    unsafe {
        fp1 = funcparm as ptr void;
    }
    var res: c_ushort = func(fp1, (&buff[0]) as ptr c_uchar, cnt);
}
