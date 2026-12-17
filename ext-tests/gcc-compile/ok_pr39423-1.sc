// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr39423-1.c
// tags: portable c89
// c-note: the uninitialised locals len, n and lfn are zero
// c-note: initialised. The for loop is a while loop with the ++n
// c-note: update sequenced at the end; the comma expression in the
// c-note: body is sequenced statement by statement. !0 is 1, and
// c-note: !(len & 0x10) is (len & 16) == 0. Pointer comparisons,
// c-note: arithmetic and dereferences are inside unsafe. foo falls
// c-note: off the end in C; a return 0 is added. name and nmlen are
// c-note: var parameters because the body assigns to them.
fn foo(var name: ptr const c_char, var nmlen: i32, flags: ptr c_char) -> i32 {
    var nonspc: ptr const c_char = null;
    var len: i32 = 0;
    var n: i32 = 0;
    var lfn: i32 = 0;
    var needlfn: [2]i32 = [0, ..];
    var dotspc: [2]i32 = [0, ..];
    var locale: [2]c_uchar = [0, ..];
    unsafe {
        nonspc = name + ((nmlen - 1) as usize);
    }
    while (true) {
        var cond: bool = false;
        unsafe {
            cond = (nonspc >= name) && ((*nonspc) == (' ' as c_char));
        }
        if (!cond) {
            break;
        }
        if (nmlen == 0) {
            var idx1: usize = 0;
            unsafe {
                idx1 = if (name >= nonspc) { 1 as usize } else { 0 as usize };
            }
            var idx2: usize = if (n != 0) { 1 as usize } else { 0 as usize };
            needlfn[idx1] = 1;
            dotspc[idx2] = locale[0] as i32;
            n -= 1;
            unsafe {
                name = name + (len as usize);
            }
            nmlen = nmlen - len;
        }
        n += 1;
    }
    if (lfn == 0 && (((dotspc[0] == 32) && ((len & 16) == 0)) || (dotspc[0] == 46))) {
        return 22;
    }
    if (!((needlfn[0] != 0) || (needlfn[1] != 0))) {
        unsafe {
            *flags = ((*flags) as i32 | 2) as c_char;
        }
    }
    return 0;
}
