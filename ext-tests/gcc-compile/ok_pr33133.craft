// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr33133.c
// tags: portable c89 needs-cpp needs-libc
// c-note: the dg -fpermissive option line is dropped. The forward
// c-note: prototype of newpassencrypt is dropped (single definition). The
// c-note: parameters old/new/out are spelled oldp/newp/out (new is
// c-note: reserved). The pointer walk bx from old+7 down becomes an index
// c-note: loop over oldp; bx[-1] and *bx become oldp[bx - 1] and oldp[bx],
// c-note: sequenced through i32 temps. All char arithmetic is done in i32
// c-note: and cast back to c_char.
use strmod = cinclude("string.h");
var newshuffle: [272]c_char = [
    0x0f as c_char, 0x08 as c_char, 0x05 as c_char, 0x07 as c_char, 0x0c as c_char, 0x02 as c_char, 0x0e as c_char, 0x09 as c_char, 0x00 as c_char, 0x01 as c_char, 0x06 as c_char, 0x0d as c_char,
    0x03 as c_char, 0x04 as c_char, 0x0b as c_char, 0x0a as c_char, 0x02 as c_char, 0x0c as c_char, 0x0e as c_char, 0x06 as c_char, 0x0f as c_char, 0x00 as c_char, 0x01 as c_char, 0x08 as c_char,
    0x0d as c_char, 0x03 as c_char, 0x0a as c_char, 0x04 as c_char, 0x09 as c_char, 0x0b as c_char, 0x05 as c_char, 0x07 as c_char, 0x05 as c_char, 0x02 as c_char, 0x09 as c_char, 0x0f as c_char,
    0x0c as c_char, 0x04 as c_char, 0x0d as c_char, 0x00 as c_char, 0x0e as c_char, 0x0a as c_char, 0x06 as c_char, 0x08 as c_char, 0x0b as c_char, 0x01 as c_char, 0x03 as c_char, 0x07 as c_char,
    0x0f as c_char, 0x0d as c_char, 0x02 as c_char, 0x06 as c_char, 0x07 as c_char, 0x08 as c_char, 0x05 as c_char, 0x09 as c_char, 0x00 as c_char, 0x04 as c_char, 0x0c as c_char, 0x03 as c_char,
    0x01 as c_char, 0x0a as c_char, 0x0b as c_char, 0x0e as c_char, 0x05 as c_char, 0x0e as c_char, 0x02 as c_char, 0x0b as c_char, 0x0d as c_char, 0x0a as c_char, 0x07 as c_char, 0x00 as c_char,
    0x08 as c_char, 0x06 as c_char, 0x04 as c_char, 0x01 as c_char, 0x0f as c_char, 0x0c as c_char, 0x03 as c_char, 0x09 as c_char, 0x08 as c_char, 0x02 as c_char, 0x0f as c_char, 0x0a as c_char,
    0x05 as c_char, 0x09 as c_char, 0x06 as c_char, 0x0c as c_char, 0x00 as c_char, 0x0b as c_char, 0x01 as c_char, 0x0d as c_char, 0x07 as c_char, 0x03 as c_char, 0x04 as c_char, 0x0e as c_char,
    0x0e as c_char, 0x08 as c_char, 0x00 as c_char, 0x09 as c_char, 0x04 as c_char, 0x0b as c_char, 0x02 as c_char, 0x07 as c_char, 0x0c as c_char, 0x03 as c_char, 0x0a as c_char, 0x05 as c_char,
    0x0d as c_char, 0x01 as c_char, 0x06 as c_char, 0x0f as c_char, 0x01 as c_char, 0x04 as c_char, 0x08 as c_char, 0x0a as c_char, 0x0d as c_char, 0x0b as c_char, 0x07 as c_char, 0x0e as c_char,
    0x05 as c_char, 0x0f as c_char, 0x03 as c_char, 0x09 as c_char, 0x00 as c_char, 0x02 as c_char, 0x06 as c_char, 0x0c as c_char, 0x05 as c_char, 0x03 as c_char, 0x0c as c_char, 0x08 as c_char,
    0x0b as c_char, 0x02 as c_char, 0x0e as c_char, 0x0a as c_char, 0x04 as c_char, 0x01 as c_char, 0x0d as c_char, 0x00 as c_char, 0x06 as c_char, 0x07 as c_char, 0x0f as c_char, 0x09 as c_char,
    0x06 as c_char, 0x00 as c_char, 0x0b as c_char, 0x0e as c_char, 0x0d as c_char, 0x04 as c_char, 0x0c as c_char, 0x0f as c_char, 0x07 as c_char, 0x02 as c_char, 0x08 as c_char, 0x0a as c_char,
    0x01 as c_char, 0x05 as c_char, 0x03 as c_char, 0x09 as c_char, 0x0b as c_char, 0x05 as c_char, 0x0a as c_char, 0x0e as c_char, 0x0f as c_char, 0x01 as c_char, 0x0c as c_char, 0x00 as c_char,
    0x06 as c_char, 0x04 as c_char, 0x02 as c_char, 0x09 as c_char, 0x03 as c_char, 0x0d as c_char, 0x07 as c_char, 0x08 as c_char, 0x07 as c_char, 0x02 as c_char, 0x0a as c_char, 0x00 as c_char,
    0x0e as c_char, 0x08 as c_char, 0x0f as c_char, 0x04 as c_char, 0x0c as c_char, 0x0b as c_char, 0x09 as c_char, 0x01 as c_char, 0x05 as c_char, 0x0d as c_char, 0x03 as c_char, 0x06 as c_char,
    0x07 as c_char, 0x04 as c_char, 0x0f as c_char, 0x09 as c_char, 0x05 as c_char, 0x01 as c_char, 0x0c as c_char, 0x0b as c_char, 0x00 as c_char, 0x03 as c_char, 0x08 as c_char, 0x0e as c_char,
    0x02 as c_char, 0x0a as c_char, 0x06 as c_char, 0x0d as c_char, 0x09 as c_char, 0x04 as c_char, 0x08 as c_char, 0x00 as c_char, 0x0a as c_char, 0x03 as c_char, 0x01 as c_char, 0x0c as c_char,
    0x05 as c_char, 0x0f as c_char, 0x07 as c_char, 0x02 as c_char, 0x0b as c_char, 0x0e as c_char, 0x06 as c_char, 0x0d as c_char, 0x09 as c_char, 0x05 as c_char, 0x04 as c_char, 0x07 as c_char,
    0x0e as c_char, 0x08 as c_char, 0x03 as c_char, 0x01 as c_char, 0x0d as c_char, 0x0b as c_char, 0x0c as c_char, 0x02 as c_char, 0x00 as c_char, 0x0f as c_char, 0x06 as c_char, 0x0a as c_char,
    0x09 as c_char, 0x0a as c_char, 0x0b as c_char, 0x0d as c_char, 0x05 as c_char, 0x03 as c_char, 0x0f as c_char, 0x00 as c_char, 0x01 as c_char, 0x0c as c_char, 0x08 as c_char, 0x07 as c_char,
    0x06 as c_char, 0x04 as c_char, 0x0e as c_char, 0x02 as c_char, 0x03 as c_char, 0x0e as c_char, 0x0f as c_char, 0x02 as c_char, 0x0d as c_char, 0x0c as c_char, 0x04 as c_char, 0x05 as c_char,
    0x09 as c_char, 0x06 as c_char, 0x00 as c_char, 0x01 as c_char, 0x0b as c_char, 0x07 as c_char, 0x0a as c_char, 0x08 as c_char,
];
fn newpassencrypt(oldp: ptr c_char, newp: ptr c_char, out: ptr c_char) -> void {
    var copy: [8]c_char = [0, ..];
    var ch: c_char = 0;
    for (var i: i32 = 0; i < 16; i += 1) {
        unsafe {
            var bx: i32 = 7;
            while (bx > 0) {
                var prev: i32 = oldp[(bx - 1) as usize] as i32;
                var cur: i32 = oldp[bx as usize] as i32;
                oldp[bx as usize] = (((prev >> 4) & 15) | (cur << 4)) as c_char;
                bx -= 1;
            }
        }
        for (var di: i32 = 0; di < 16; di += 1) {
            var idx: i32 = 0;
            unsafe {
                idx = newshuffle[(di + 256) as usize] as i32;
            }
            if ((idx & 1) != 0) {
                unsafe {
                    ch = ((copy[(idx / 2) as usize] as i32 >> 4) & 15) as c_char;
                }
            } else {
                unsafe {
                    ch = (copy[(idx / 2) as usize] as i32 & 15) as c_char;
                }
            }
            unsafe {
                var ov: i32 = out[(di / 2) as usize] as i32;
                var add: i32 = if ((di & 1) != 0) { (ch as i32) << 4 } else { ch as i32 };
                out[(di / 2) as usize] = (ov | add) as c_char;
            }
        }
        unsafe {
            strmod.memcpy((&copy[0]) as ptr void, out as ptr const void, 8);
        }
    }
}
