// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/930529-1.c
// tags: portable c89 needs-libc
// c-note: struct tags r/km/f1 become r_s/km_s/f1_s; the f1 field
// c-note: named fn is renamed fn_s (fn is a keyword). g is called
// c-note: with varying arity in C (a prototype-less declaration),
// c-note: so it is declared variadic in the extern C block; b and
// c-note: w keep their declared shapes. midn/cr/sp/cs are implicit
// c-note: declarations given extern C shapes matching their call
// c-note: sites (sp keeps its implicit int return and is cast
// c-note: to c_char for the fs[0] store). memcmp is hand-declared (cinclude string.h has no
// c-note: memcmp); strlen/strcmp come from cinclude string.h.
// c-note: The goto L exits are flattened to a goto_end flag
// c-note: guarding the remaining sections, with the final call
// c-note: unconditional at the label. The K&R parameters are
// c-note: typed; h is a var parameter because it is reassigned.
// c-note: All global accesses, indexing, field writes through
// c-note: pointers, pointer differences/casts and address-of
// c-note: forms are sequenced through temps inside unsafe.
use strs = cinclude("string.h");
struct r_s {
    d1: i32,
    d2: i32
}
struct km_s {
    d: i32
}
struct f1_s {
    fn_s: ptr c_char,
    fd: ptr c_char,
    fs: ptr c_char,
    ic: ptr c_char,
    ff: () -> void
}
extern "C" {
    fn memcmp(a: ptr void, b: ptr void, n: usize) -> c_int;
    fn g(...) -> c_int;
    fn b() -> void;
    fn w(p: ptr r_s) -> ptr c_char;
    fn midn(s: ptr c_char, n: i32) -> i32;
    fn cr(p: ptr f1_s, n: i32) -> ptr f1_s;
    fn sp(n: i32) -> i32;
    fn cs(s: ptr c_char) -> ptr c_char;
}
var y: i32 = 0;
var bs: ptr r_s = null;
var bv: i32 = 0;
var q: ptr ptr km_s = null;
var mns: ptr ptr c_char = null;
var nm: i32 = 0;
var z: ptr ptr f1_s = null;
fn f(km: ptr c_char, var h: ptr c_char) -> i32 {
    var t: ptr f1_s = null;
    var map: i32 = 0;
    var V: i32 = 0;
    var c: i32 = 0;
    var r: r_s = r_s { d1: 0, d2: 0 };
    var cm: ptr f1_s = null;
    var goto_end: bool = false;
    map = midn(km, strs.strlen(km) as i32);
    var gr: c_int = g((&V) as ptr i32, (&cm) as ptr f1_s, h, strs.strlen(h) as i32);
    if (gr == 0) {
        unsafe {
            var zv: ptr f1_s = z[V as usize];
            c = (((cm as usize) - (zv as usize)) as i32);
        }
        goto_end = true;
    }
    if (!goto_end) {
        var nmv: i32 = 0;
        unsafe {
            nmv = nm;
        }
        c = 0;
        while (c < nmv) {
            var same: c_int = 0;
            var sp2: ptr c_char = null;
            unsafe {
                var mnsv: ptr ptr c_char = mns;
                sp2 = mnsv[c as usize];
            }
            same = strs.strcmp(h, sp2);
            if (same == 0) {
                V = -1;
                goto_end = true;
                break;
            }
            c += 1;
        }
    }
    if (!goto_end) {
        var yv: i32 = 0;
        unsafe {
            yv = y;
        }
        c = 0;
        while (c < yv) {
            var mc: c_int = 0;
            var bpv: ptr void = null;
            var rp: ptr void = null;
            unsafe {
                var bsp: ptr r_s = bs;
                bpv = (&bsp[c as usize]) as ptr void;
                rp = (&r) as ptr void;
            }
            mc = memcmp(bpv, rp, 8);
            if (mc == 0) {
                goto_end = true;
                break;
            }
            c += 1;
        }
    }
    if (!goto_end) {
        h = w((&r) as ptr r_s);
        var bvv: i32 = 0;
        unsafe {
            bvv = bv;
        }
        if (bvv == 0) {
            var gi: c_int = g(8);
            var gi2: c_int = g(20);
            unsafe {
                bs = (gi as c_long) as ptr r_s;
                t = (gi2 as c_long) as ptr f1_s;
            }
        } else {
            var yv2: i32 = 0;
            unsafe {
                yv2 = y;
            }
            var bsp2: ptr r_s = null;
            unsafe {
                bsp2 = bs;
            }
            var gi3: c_int = g(bsp2, yv2 * 8);
            unsafe {
                bs = (gi3 as c_long) as ptr r_s;
            }
            var zbv: ptr f1_s = null;
            unsafe {
                zbv = z[bvv as usize];
            }
            var crv: ptr f1_s = cr(zbv, (1 + yv2) * 20);
            unsafe {
                z[bvv as usize] = crv;
                t = (&zbv[(yv2 - 1) as usize]) as ptr f1_s;
            }
        }
        var yv3: i32 = 0;
        unsafe {
            yv3 = y;
        }
        var spv: i32 = sp(yv3 - 1);
        var csv: ptr c_char = cs(h);
        unsafe {
            bs[(yv3 - 1) as usize] = r;
            (*t).fs[0 as usize] = spv as c_char;
            (*t).fs[1 as usize] = 0;
            (*t).ic = null;
            (*t).fd = null;
            (*t).fn_s = csv;
            (*t).ff = b;
        }
    }
    var qp: ptr km_s = null;
    unsafe {
        qp = q[map as usize];
    }
    g(qp, V, c);
    return 0;
}
