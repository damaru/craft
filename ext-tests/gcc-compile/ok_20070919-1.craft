// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20070919-1.c
// tags: portable c89
// c-note: int16_t/uint8_t are spelled c_short/c_uchar. The const
// c-note: uint8_t c[33] parameter decays to ptr const c_uchar and is a
// c-note: var parameter because the body steps it. Each *c++ is
// c-note: sequenced as read into a temporary, then step. All pointer
// c-note: dereference, field-through-pointer and index operations are
// c-note: inside unsafe, with values widened to i32 for the shifts and
// c-note: masks and narrowed back to c_short on assignment. The missing
// c-note: return is added as return 0.
struct gsm0610_frame_t {
    LARc: [8]c_short,
    Nc: [4]c_short,
    bc: [4]c_short,
    Mc: [4]c_short,
    xmaxc: [4]c_short,
    xMc: [4][13]c_short
}
fn gsm0610_unpack_voip(s: ptr gsm0610_frame_t, var c: ptr const c_uchar) -> i32 {
    var t: c_uchar = 0;
    for (var i: i32 = 0; i < 4; i += 1) {
        unsafe {
            (*s).Nc[i as usize] = (((*c as i32) >> 1) & 127) as c_short;
            t = *c;
            c = c + 1;
            (*s).bc[i as usize] = (((t as i32) & 1) << 1) as c_short;
            (*s).bc[i as usize] = (((*s).bc[i as usize] as i32) | (((*c as i32) >> 7) & 1)) as c_short;
            (*s).Mc[i as usize] = (((*c as i32) >> 5) & 3) as c_short;
            t = *c;
            c = c + 1;
            (*s).xmaxc[i as usize] = (((t as i32) & 31) << 1) as c_short;
            (*s).xmaxc[i as usize] = (((*s).xmaxc[i as usize] as i32) | (((*c as i32) >> 7) & 1)) as c_short;
            (*s).xMc[i as usize][0 as usize] = (((*c as i32) >> 4) & 7) as c_short;
            (*s).xMc[i as usize][1 as usize] = (((*c as i32) >> 1) & 7) as c_short;
            t = *c;
            c = c + 1;
            (*s).xMc[i as usize][2 as usize] = (((t as i32) & 7) << 2) as c_short;
            (*s).xMc[i as usize][2 as usize] = (((*s).xMc[i as usize][2 as usize] as i32) | (((*c as i32) >> 6) & 3)) as c_short;
            (*s).xMc[i as usize][3 as usize] = (((*c as i32) >> 3) & 7) as c_short;
            t = *c;
            c = c + 1;
            (*s).xMc[i as usize][4 as usize] = ((t as i32) & 7) as c_short;
            (*s).xMc[i as usize][10 as usize] = (((*s).xMc[i as usize][10 as usize] as i32) | (((*c as i32) >> 6) & 3)) as c_short;
            (*s).xMc[i as usize][11 as usize] = (((*c as i32) >> 3) & 7) as c_short;
            t = *c;
            c = c + 1;
            (*s).xMc[i as usize][12 as usize] = ((t as i32) & 7) as c_short;
        }
    }
    return 0;
}
