// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr37573.c
// tags: portable c89 needs-libc gcc-ext
// c-note: noinline attributes are dropped. The globals p and q
// c-note: are renamed p_arr and q_arr (bar has parameters p and q).
// c-note: __builtin_memcmp becomes an element loop. Shifts on
// c-note: c_uint values are multiplications/divisions by
// c-note: powers of two, and the large masks are composed from
// c-note: 16-bit chunks because c_uint literals above 65535 are
// c-note: rejected in value contexts. The post-increment s->a++ and
// c-note: the *p++ ^= loop are sequenced explicitly; reads and
// c-note: writes through the ptr locals are inside unsafe.
extern "C" {
    fn abort() -> void;
}
struct S_s {
    a: ptr c_uint,
    b: c_uint,
    c: [624]c_uint
}
var p_arr: [23]c_uchar = [0xc0, 0x49, 0x17, 0x32, 0x62, 0x1e, 0x2e, 0xd5, 0x4c, 0x19, 0x28, 0x49, 0x91, 0xe4, 0x72, 0x83, 0x91, 0x3d, 0x93, 0x83, 0xb3, 0x61, 0x38];
var q_arr: [23]c_uchar = [0x3e, 0x41, 0x55, 0x54, 0x4f, 0x49, 0x54, 0x20, 0x55, 0x4e, 0x49, 0x43, 0x4f, 0x44, 0x45, 0x20, 0x53, 0x43, 0x52, 0x49, 0x50, 0x54, 0x3c];
fn foo(s_ptr: ptr S_s) -> c_uchar {
    var sp: ptr S_s = s_ptr;
    var nb: c_uint = 0 as c_uint;
    unsafe {
        (*sp).b = (*sp).b - (1 as c_uint);
        nb = (*sp).b;
    }
    if (nb == (0 as c_uint)) {
        var cptr: ptr c_uint = null;
        unsafe {
            cptr = (&((*sp).c[0 as usize])) as ptr c_uint;
            (*sp).a = cptr;
        }
        var m_and: c_uint = (32767 as c_uint) * (65536 as c_uint) + (65534 as c_uint);
        var m_poly: c_uint = (39176 as c_uint) * (65536 as c_uint) + (45279 as c_uint);
        for (var ii: i32 = 0; ii < 227; ii += 1) {
            var ci: c_uint = 0 as c_uint;
            var ci1: c_uint = 0 as c_uint;
            var ci397: c_uint = 0 as c_uint;
            unsafe {
                ci = cptr[ii as usize];
                ci1 = cptr[(ii + 1) as usize];
                ci397 = cptr[(ii + 397) as usize];
            }
            var t1: c_uint = (((ci ^ ci1) & m_and) ^ ci) / (2 as c_uint);
            var t2: c_uint = ((0 as c_uint) - (ci1 & (1 as c_uint))) & m_poly;
            var nv: c_uint = (t1 ^ t2) ^ ci397;
            unsafe {
                cptr[ii as usize] = nv;
            }
        }
    }
    var ap: ptr c_uint = null;
    var r: c_uint = 0 as c_uint;
    unsafe {
        ap = (*sp).a;
        r = *ap;
        (*sp).a = ap + 1;
    }
    var m_a: c_uint = (65338 as c_uint) * (65536 as c_uint) + (22701 as c_uint);
    var m_b: c_uint = (65535 as c_uint) * (65536 as c_uint) + (57228 as c_uint);
    r = r ^ (r / (2048 as c_uint));
    r = r ^ ((r & m_a) * (128 as c_uint));
    r = r ^ ((r & m_b) * (32768 as c_uint));
    r = r ^ (r / (262144 as c_uint));
    return (r / (2 as c_uint)) as c_uchar;
}
fn bar(var pp: ptr c_uchar, var qq: c_uint, rr: c_uint) -> void {
    var s: S_s = S_s { a: null, b: 0 as c_uint, c: [0, ..] };
    var cptr: ptr c_uint = (&s.c[0 as usize]) as ptr c_uint;
    unsafe {
        *cptr = rr;
    }
    var m_init: c_uint = (27655 as c_uint) * (65536 as c_uint) + (35173 as c_uint);
    var sh30: c_uint = (32768 as c_uint) * (32768 as c_uint);
    var ii: i32 = 1;
    while (ii < 624) {
        var prev: c_uint = 0 as c_uint;
        unsafe {
            prev = cptr[(ii - 1) as usize];
        }
        var xv: c_uint = (prev / sh30) ^ prev;
        var nv: c_uint = (ii as c_uint) + (m_init * xv);
        unsafe {
            cptr[ii as usize] = nv;
        }
        ii += 1;
    }
    s.b = 1 as c_uint;
    while (true) {
        if (qq == (0 as c_uint)) {
            break;
        }
        qq = qq - (1 as c_uint);
        var fv: c_uchar = foo((&s) as ptr S_s);
        var cur: c_uchar = 0 as c_uchar;
        unsafe {
            cur = *pp;
            *pp = (cur ^ fv) as c_uchar;
            pp = pp + 1;
        }
    }
}
fn main() -> i32 {
    var s_val: c_uint = 23 as c_uint;
    var pp: ptr c_uchar = null;
    unsafe {
        pp = (&p_arr[0 as usize]) as ptr c_uchar;
    }
    bar(pp, s_val, s_val + (41566 as c_uint));
    for (var k: i32 = 0; k < 23; k += 1) {
        var pv: c_uchar = 0 as c_uchar;
        var qv: c_uchar = 0 as c_uchar;
        unsafe {
            pv = p_arr[k as usize];
            qv = q_arr[k as usize];
        }
        if (pv != qv) {
            abort();
        }
    }
    return 0;
}
