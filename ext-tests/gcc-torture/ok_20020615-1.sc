// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20020615-1.c
// tags: portable c89 needs-libc
// c-note: struct types get S names; the ternary expressions become
// c-note: if/else; comma assignments are sequential; pointer field reads
// c-note: are inside unsafe; static arrays become const arrays and pointer
// c-note: arithmetic on &arr[0] is inside unsafe.
use libc = cinclude("stdlib.h");
struct FontHints { axes_swapped: i32, x_inverted: i32, y_inverted: i32 }
struct GsFixedPoint { x: c_long, y: c_long }
fn line_hints(fh: ptr FontHints, p0: ptr GsFixedPoint, p1: ptr GsFixedPoint) -> i32 {
    var dx: c_long = 0;
    var dy: c_long = 0;
    var adx: c_long = 0;
    var ady: c_long = 0;
    var xi: i32 = 0;
    var yi: i32 = 0;
    var hints: i32 = 0;
    unsafe {
        dx = (*p1).x - (*p0).x;
        dy = (*p1).y - (*p0).y;
        xi = (*fh).x_inverted;
        yi = (*fh).y_inverted;
        if (xi != 0) {
            dx = 0 - dx;
        }
        if (yi != 0) {
            dy = 0 - dy;
        }
        if ((*fh).axes_swapped != 0) {
            var t: c_long = dx;
            var ti: i32 = xi;
            dx = dy;
            xi = yi;
            dy = t;
            yi = ti;
        }
        if (dx < 0 as c_long) {
            adx = 0 - dx;
        } else {
            adx = dx;
        }
        if (dy < 0 as c_long) {
            ady = 0 - dy;
        } else {
            ady = dy;
        }
        if (dy != 0 as c_long && (adx <= (ady >> 4))) {
            if (dy > 0 as c_long) {
                hints = 2;
            } else {
                hints = 1;
            }
            if (xi != 0) {
                hints = hints ^ 3;
            }
        } else if (dx != 0 as c_long && (ady <= (adx >> 4))) {
            if (dx < 0 as c_long) {
                hints = 8;
            } else {
                hints = 4;
            }
            if (yi != 0) {
                hints = hints ^ 12;
            }
        } else {
            hints = 0;
        }
        return hints;
    }
}
const fh: [3]FontHints = [
    FontHints { axes_swapped: 0, x_inverted: 1, y_inverted: 0 },
    FontHints { axes_swapped: 0, x_inverted: 0, y_inverted: 1 },
    FontHints { axes_swapped: 0, x_inverted: 0, y_inverted: 0 },
];
const gsf: [4]GsFixedPoint = [
    GsFixedPoint { x: 0x30000 as c_long, y: 0x13958 as c_long },
    GsFixedPoint { x: 0x30000 as c_long, y: 0x18189 as c_long },
    GsFixedPoint { x: 0x13958 as c_long, y: 0x30000 as c_long },
    GsFixedPoint { x: 0x18189 as c_long, y: 0x30000 as c_long },
];
fn main() -> i32 {
    var fhp: ptr FontHints = null;
    var gp: ptr GsFixedPoint = null;
    unsafe {
        fhp = (&fh[0]) as ptr FontHints;
        gp = (&gsf[0]) as ptr GsFixedPoint;
        if (line_hints(fhp, gp, gp + 1) != 1 || line_hints(fhp + 1, gp + 2, gp + 3) != 8 || line_hints(fhp + 2, gp + 2, gp + 3) != 4) {
            libc.abort();
        }
    }
    libc.exit(0);
    return 0;
}
