// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20031125-1.c
// tags: portable c89
// c-note: the do{}while(--bh) loop becomes a while(true) with the
// c-note: predecrement sequenced at the end; *src++ reads are
// c-note: sequenced as read then step; the shadowed inner x is
// c-note: renamed x1; (dst + pitch*x)[0] is spelled as a deref
// c-note: of the offset pointer; _offsetTable is a var global
// c-note: read in unsafe.
var _offsetTable: ptr c_short = null;
fn proc4WithoutFDFE(var dst: ptr c_char, var src: ptr const c_char, next_offs: i32, bw: i32, var bh: i32, pitch: i32) -> void {
    while (true) {
        var i: i32 = bw;
        var code: i32 = 0;
        unsafe {
            code = ((*src) as i32);
            src = src + 1;
        }
        var x: i32 = 0;
        var l: i32 = 0;
        var length: i32 = 0;
        unsafe {
            length = ((*src) as i32) + 1;
            src = src + 1;
        }
        while (l < length) {
            var x1: i32 = 0;
            while (x1 < 4) {
                x1 += 1;
            }
            if (i == 0) {
                unsafe {
                    dst = dst + ((pitch * 3) as usize);
                }
            }
            l += 1;
        }
        var offv: c_short = 0;
        unsafe {
            offv = _offsetTable[code as usize];
        }
        var dst2: ptr c_char = null;
        unsafe {
            dst2 = dst + (((offv as i32) + next_offs) as usize);
        }
        while (x < 4) {
            unsafe {
                var dp: ptr c_char = dst + ((pitch * x) as usize);
                var sp: ptr c_char = dst2 + ((pitch * x) as usize);
                *dp = *sp;
            }
            x += 1;
        }
        unsafe {
            dst = dst + ((pitch * 3) as usize);
        }
        bh = bh - 1;
        if (bh == 0) {
            break;
        }
    }
}
