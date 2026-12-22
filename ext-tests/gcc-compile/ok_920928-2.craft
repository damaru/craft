// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/920928-2.c
// tags: portable c89 gcc-ext
// c-note: K&R definition normalised: p has the typedef t type (ptr to
// c-note: the outer struct, whose i field points at the inner struct;
// c-note: both anonymous structs are named). Implicit-int return of g
// c-note: becomes void. f and ff are implicit declarations in C and
// c-note: become extern "C" declarations. Short arithmetic is spelled
// c-note: out with as i32 / as c_short conversions following the C
// c-note: casts. All dereferences of p->i->d and reads of p->i->b are
// c-note: inside a single unsafe block per iteration.
struct inner_s {
    d: ptr c_char,
    b: i32
}
struct outer_s {
    i: ptr inner_s
}
type t = ptr outer_s;
extern "C" {
    fn f(x: f64) -> f64;
    fn ff(p: t, a: i32, b: i32) -> i32;
}
fn g(p: t) -> void {
    var x: c_short = 0;
    var y: c_short = 0;
    var delta: c_short = 0;
    var s: c_short = 0;
    var w: c_short = 0;
    var h: c_short = 0;
    var fx: c_short = 0;
    var fy: c_short = 0;
    var tx: c_short = 0;
    var ty: c_short = 0;
    var q1: i32 = 0;
    var q2: i32 = 0;
    var q3: i32 = 0;
    var q4: i32 = 0;
    h = f((((ty as f64) - (fy as f64)) / 2.0) + 0.5) as c_short;
    var d1: c_short = ((tx as i32) - (fx as i32)) as c_short;
    var d2: c_short = ((ty as i32) - (fy as i32)) as c_short;
    var sval: i32 = 0;
    if ((d1 as i32) < (d2 as i32)) {
        sval = d1 as i32;
    } else {
        sval = d2 as i32;
    }
    s = (sval % 2) as c_short;
    var mv: i32 = 0;
    if ((w as i32) < (h as i32)) {
        mv = w as i32;
    } else {
        mv = h as i32;
    }
    delta = (mv - (s as i32)) as c_short;
    for (x = 0; x <= delta; x = (x + 1) as c_short) {
        for (y = (1 - (s as i32)) as c_short; y <= delta; y = (y + 1) as c_short) {
            unsafe {
                var inner: ptr inner_s = (*p).i;
                var base: ptr c_char = (*inner).d;
                var stride: i32 = (*inner).b;
                var n1: i32 = (fx as i32) + (w as i32) + (x as i32);
                var idx1: i32 = n1 / 8 + (((fy as i32) + (h as i32) + (y as i32)) * stride);
                var byte1: i32 = base[idx1] as i32;
                var mask1: i32 = 1 << (n1 % 8);
                if ((byte1 & mask1) != 0) {
                    q1 = 1;
                } else {
                    q1 = 0;
                }
                var n2: i32 = (fx as i32) + (w as i32) + (y as i32);
                var idx2: i32 = n2 / 8 + (((fy as i32) + (h as i32) - (s as i32) - (x as i32)) * stride);
                var byte2: i32 = base[idx2] as i32;
                var mask2: i32 = 1 << (n2 % 8);
                if ((byte2 & mask2) != 0) {
                    q2 = 1;
                } else {
                    q2 = 0;
                }
                var n3: i32 = (fx as i32) + (w as i32) - (s as i32) - (x as i32);
                var idx3: i32 = n3 / 8 + (((fy as i32) + (h as i32) - (s as i32) - (y as i32)) * stride);
                var byte3: i32 = base[idx3] as i32;
                var mask3: i32 = 1 << (n3 % 8);
                if ((byte3 & mask3) != 0) {
                    q3 = 1;
                } else {
                    q3 = 0;
                }
                var n4: i32 = (fx as i32) + (w as i32) - (s as i32) - (y as i32);
                var idx4: i32 = n4 / 8 + (((fy as i32) + (h as i32) + (x as i32)) * stride);
                var byte4: i32 = base[idx4] as i32;
                var mask4: i32 = 1 << (n4 % 8);
                if ((byte4 & mask4) != 0) {
                    q4 = 1;
                } else {
                    q4 = 0;
                }
            }
            if (q4 != q1) {
                var a4: i32 = (fx as i32) + (w as i32) - (s as i32) - (y as i32);
                var b4: i32 = (fy as i32) + (h as i32) + (x as i32);
                ff(p, a4, b4);
            }
        }
    }
}
