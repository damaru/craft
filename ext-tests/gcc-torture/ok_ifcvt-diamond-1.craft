// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ifcvt-diamond-1.c
// tags: portable c99 needs-libc gcc-ext
// c-note: __attribute__((noipa)) is dropped and __builtin_expect(e, 1) becomes
// c-note: e; __builtin_abort becomes abort. long maps to c_long. The local
// c-note: named type is renamed typ (type is reserved) and next is renamed
// c-note: nxt. Ternaries become if/else expressions, uninitialized locals
// c-note: start at 0, and all accesses to the g1/g2/g3 globals are in unsafe.
extern "C" {
    fn abort() -> void;
}
var g1: c_long = 0;
var g2: c_long = 0;
var g3: c_long = 0;
fn diamond2(c: c_long, x: c_long, y: c_long) -> void {
    var a: c_long = 0;
    var b: c_long = 0;
    if ((c & 3) != 0) {
        a = x + 1;
        b = y - 2;
    } else {
        a = x * 4;
        b = y + 9;
    }
    unsafe {
        g1 = a;
        g2 = b;
    }
}
fn diamond3(c: c_long, p: c_long, q: c_long) -> void {
    var a: c_long = 0;
    var b: c_long = 0;
    var d: c_long = 0;
    if (c > 0) {
        a = p ^ q;
        b = a + 7;
        d = q * 2;
    } else {
        a = p & q;
        b = q | 1;
        d = p - 3;
    }
    unsafe {
        g1 = a;
        g2 = b;
        g3 = d;
    }
}
fn diamond_then2_else1(c: c_long, x: c_long, y: c_long) -> void {
    var a: c_long = x;
    var b: c_long = y;
    if (c < 0) {
        a = x + 100;
        b = y + 200;
    } else {
        a = x - 50;
    }
    unsafe {
        g1 = a;
        g2 = b;
    }
}
fn diamond_reversed_then2_else1(c: c_long, x: c_long) -> void {
    var typ: c_long = c & 3;
    var nxt: c_long = typ;
    var advance: c_long = 0;
    if (typ != 0) {
        advance = typ + 1;
    } else {
        nxt = x + 1;
        advance = x + 2;
    }
    unsafe {
        g1 = nxt;
        g2 = advance;
    }
}
fn diamond_unmatched_liveouts(c: c_long, p: c_long, q: c_long) -> void {
    var a: c_long = 100;
    var t: c_long = 300;
    var e: c_long = 200;
    if ((c & 4) != 0) {
        a = p + q;
        t = p * 2;
    } else {
        a = p - q;
        e = q * 2;
    }
    unsafe {
        g1 = a;
        g2 = e;
        g3 = t;
    }
}
fn main() -> i32 {
    var gv1: c_long = 0;
    var gv2: c_long = 0;
    var gv3: c_long = 0;
    for (var c: c_long = -4; c <= 12; c += 1) {
        for (var p: c_long = -6; p <= 6; p += 1) {
            for (var q: c_long = -6; q <= 6; q += 1) {
                diamond2(c, p, q);
                unsafe {
                    gv1 = g1;
                    gv2 = g2;
                }
                var d2a: c_long = if ((c & 3) != 0) { p + 1 } else { p * 4 };
                var d2b: c_long = if ((c & 3) != 0) { q - 2 } else { q + 9 };
                if ((gv1 != d2a) || (gv2 != d2b)) {
                    abort();
                }
                diamond3(c, p, q);
                unsafe {
                    gv1 = g1;
                    gv2 = g2;
                    gv3 = g3;
                }
                var d3a: c_long = if (c > 0) { p ^ q } else { p & q };
                var d3b: c_long = if (c > 0) { d3a + 7 } else { q | 1 };
                var d3d: c_long = if (c > 0) { q * 2 } else { p - 3 };
                if ((gv1 != d3a) || (gv2 != d3b) || (gv3 != d3d)) {
                    abort();
                }
                diamond_then2_else1(c, p, q);
                unsafe {
                    gv1 = g1;
                    gv2 = g2;
                }
                var tea: c_long = if (c < 0) { p + 100 } else { p - 50 };
                var teb: c_long = if (c < 0) { q + 200 } else { q };
                if ((gv1 != tea) || (gv2 != teb)) {
                    abort();
                }
                diamond_reversed_then2_else1(c, p);
                unsafe {
                    gv1 = g1;
                    gv2 = g2;
                }
                var rtyp: c_long = c & 3;
                var rea: c_long = if (rtyp != 0) { rtyp } else { p + 1 };
                var reb: c_long = if (rtyp != 0) { rtyp + 1 } else { p + 2 };
                if ((gv1 != rea) || (gv2 != reb)) {
                    abort();
                }
                diamond_unmatched_liveouts(c, p, q);
                unsafe {
                    gv1 = g1;
                    gv2 = g2;
                    gv3 = g3;
                }
                var uea: c_long = if ((c & 4) != 0) { p + q } else { p - q };
                var ueb: c_long = if ((c & 4) != 0) { 200 } else { q * 2 };
                var ued: c_long = if ((c & 4) != 0) { p * 2 } else { 300 };
                if ((gv1 != uea) || (gv2 != ueb) || (gv3 != ued)) {
                    abort();
                }
            }
        }
    }
    return 0;
}
