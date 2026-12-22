// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/bswap-2.c
// tags: portable c89 needs-libc gcc-ext needs-cpp
// c-note: uint32_t (via __UINT32_TYPE__) maps to c_uint; __CHAR_BIT__ folds
// c-note: to 8. The bit-field struct/union is modelled directly: each
// c-note: partial-read field is the low 7 bits of the matching inval byte,
// c-note: and the union parameter becomes the plain ok struct. The
// c-note: parameter named in is renamed inp (in is reserved). The char*
// c-note: parameters are copied to locals before dereference writes, and
// c-note: all indexing/dereferences are inside unsafe. __builtin_abort
// c-note: becomes abort; noinline/noclone are dropped.

extern "C" {
    fn abort() -> void;
}
struct ok_s { f0: c_uchar, f1: c_uchar, f2: c_uchar, f3: c_uchar }
fn partial_read_le32(inp: ok_s) -> c_uint {
    var r: c_uint = (inp.f0 & (127 as c_uchar)) as c_uint;
    r = r | (((inp.f1 & (127 as c_uchar)) as c_uint) << 8);
    r = r | (((inp.f2 & (127 as c_uchar)) as c_uint) << 16);
    r = r | (((inp.f3 & (127 as c_uchar)) as c_uint) << 24);
    return r;
}
fn partial_read_be32(inp: ok_s) -> c_uint {
    var r: c_uint = (inp.f3 & (127 as c_uchar)) as c_uint;
    r = r | (((inp.f2 & (127 as c_uchar)) as c_uint) << 8);
    r = r | (((inp.f1 & (127 as c_uchar)) as c_uint) << 16);
    r = r | (((inp.f0 & (127 as c_uchar)) as c_uint) << 24);
    return r;
}
fn rd(xp: ptr c_char, idx: i32) -> c_uchar {
    var ch: c_char = 0;
    unsafe {
        ch = xp[idx as usize];
    }
    return ch as c_uchar;
}
fn fake_read_le32(x: ptr c_char, y: ptr c_char) -> c_uint {
    var xp: ptr c_char = x;
    var yp: ptr c_char = y;
    var c0: c_uchar = rd(xp, 0);
    var c1: c_uchar = rd(xp, 1);
    unsafe { *yp = 1 as c_char; }
    var c2: c_uchar = rd(xp, 2);
    var c3: c_uchar = rd(xp, 3);
    var r: c_uint = c0 as c_uint;
    r = r | ((c1 as c_uint) << 8);
    r = r | ((c2 as c_uint) << 16);
    r = r | ((c3 as c_uint) << 24);
    return r;
}
fn fake_read_be32(x: ptr c_char, y: ptr c_char) -> c_uint {
    var xp: ptr c_char = x;
    var yp: ptr c_char = y;
    var c0: c_uchar = rd(xp, 0);
    var c1: c_uchar = rd(xp, 1);
    unsafe { *yp = 1 as c_char; }
    var c2: c_uchar = rd(xp, 2);
    var c3: c_uchar = rd(xp, 3);
    var r: c_uint = c3 as c_uint;
    r = r | ((c2 as c_uint) << 8);
    r = r | ((c1 as c_uint) << 16);
    r = r | ((c0 as c_uint) << 24);
    return r;
}
fn incorrect_read_le32(x: ptr c_char, y: ptr c_char) -> c_uint {
    var xp: ptr c_char = x;
    var yp: ptr c_char = y;
    var c0: c_uchar = rd(xp, 0);
    var c1: c_uchar = rd(xp, 1);
    var c2: c_uchar = rd(xp, 2);
    var c3: c_uchar = rd(xp, 3);
    unsafe { *yp = 1 as c_char; }
    var r: c_uint = c0 as c_uint;
    r = r | ((c1 as c_uint) << 8);
    r = r | ((c2 as c_uint) << 16);
    r = r | ((c3 as c_uint) << 24);
    return r;
}
fn incorrect_read_be32(x: ptr c_char, y: ptr c_char) -> c_uint {
    var xp: ptr c_char = x;
    var yp: ptr c_char = y;
    var c0: c_uchar = rd(xp, 0);
    var c1: c_uchar = rd(xp, 1);
    var c2: c_uchar = rd(xp, 2);
    var c3: c_uchar = rd(xp, 3);
    unsafe { *yp = 1 as c_char; }
    var r: c_uint = c3 as c_uint;
    r = r | ((c2 as c_uint) << 8);
    r = r | ((c1 as c_uint) << 16);
    r = r | ((c0 as c_uint) << 24);
    return r;
}
fn main() -> i32 {
    var e1: u32 = 0x89878583;
    var e2: u32 = 0x83858789;
    var e3: u32 = 0x89018583;
    var e4: u32 = 0x83850189;
    var bfin: ok_s = ok_s { f0: 0x83 as c_uchar, f1: 0x85 as c_uchar, f2: 0x87 as c_uchar, f3: 0x89 as c_uchar };
    var out: c_uint = 0 as c_uint;
    var cin: [4]c_char = [0x83 as c_char, 0x85 as c_char, 0x87 as c_char, 0x89 as c_char];
    if (sizeof(c_uint) * (8 as usize) != (32 as usize)) {
        return 0;
    }
    bfin = ok_s { f0: 0x83 as c_uchar, f1: 0x85 as c_uchar, f2: 0x87 as c_uchar, f3: 0x89 as c_uchar };
    out = partial_read_le32(bfin);
    if (out == (e1 as c_uint)) {
        abort();
    }
    bfin = ok_s { f0: 0x83 as c_uchar, f1: 0x85 as c_uchar, f2: 0x87 as c_uchar, f3: 0x89 as c_uchar };
    out = partial_read_be32(bfin);
    if (out == (e2 as c_uint)) {
        abort();
    }
    out = fake_read_le32((&cin[0]) as ptr c_char, (&cin[2]) as ptr c_char);
    if (out != (e3 as c_uint)) {
        abort();
    }
    cin[2] = 0x87 as c_char;
    out = fake_read_be32((&cin[0]) as ptr c_char, (&cin[2]) as ptr c_char);
    if (out != (e4 as c_uint)) {
        abort();
    }
    cin[2] = 0x87 as c_char;
    out = incorrect_read_le32((&cin[0]) as ptr c_char, (&cin[2]) as ptr c_char);
    if (out != (e1 as c_uint)) {
        abort();
    }
    cin[2] = 0x87 as c_char;
    out = incorrect_read_be32((&cin[0]) as ptr c_char, (&cin[2]) as ptr c_char);
    if (out != (e2 as c_uint)) {
        abort();
    }
    return 0;
}
