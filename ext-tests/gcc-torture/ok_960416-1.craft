// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/960416-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: The df macro is expanded by hand into f_le and f_be.
// c-note: Anonymous structs inside the unions become named structs
// c-note: be_hl/le_hl. Integer-to-union casts such as (t_be)0x100000000
// c-note: become union literals through the d field. Constants above
// c-note: i32 max are composed from smaller literals. All union
// c-note: field accesses are inside unsafe.
type st = c_ulong;
type dt = c_ulonglong;
struct be_hl { h: st, l: st }
struct le_hl { l: st, h: st }
union t_be { d: dt, s: be_hl }
union t_le { d: dt, s: le_hl }
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f_le(afh: t_le, bfh: t_le) -> i32 {
    var hh: t_le = t_le { d: 0 };
    var hp: t_le = t_le { d: 0 };
    var lp: t_le = t_le { d: 0 };
    var dp: t_le = t_le { d: 0 };
    var m: t_le = t_le { d: 0 };
    var s: i32 = 0;
    unsafe {
        var ad: st = afh.s.h - afh.s.l;
        var bd: st = bfh.s.l - bfh.s.h;
        if (bd > bfh.s.l) {
            bd = (0 as st) - bd;
            s = ~s;
        }
        lp.d = (afh.s.l as dt) * (bfh.s.l as dt);
        hp.d = (afh.s.h as dt) * (bfh.s.h as dt);
        dp.d = (ad as dt) * (bd as dt);
        dp.d ^= (s as dt);
        hh.d = hp.d + (hp.s.h as dt) + (lp.s.h as dt) + (dp.s.h as dt);
        m.d = (lp.s.h as dt) + (hp.s.l as dt) + (lp.s.l as dt) + (dp.s.l as dt);
        return ((hh.s.l + m.s.l) as i32);
    }
}
fn f_be(afh: t_be, bfh: t_be) -> i32 {
    var hh: t_be = t_be { d: 0 };
    var hp: t_be = t_be { d: 0 };
    var lp: t_be = t_be { d: 0 };
    var dp: t_be = t_be { d: 0 };
    var m: t_be = t_be { d: 0 };
    var s: i32 = 0;
    unsafe {
        var ad: st = afh.s.h - afh.s.l;
        var bd: st = bfh.s.l - bfh.s.h;
        if (bd > bfh.s.l) {
            bd = (0 as st) - bd;
            s = ~s;
        }
        lp.d = (afh.s.l as dt) * (bfh.s.l as dt);
        hp.d = (afh.s.h as dt) * (bfh.s.h as dt);
        dp.d = (ad as dt) * (bd as dt);
        dp.d ^= (s as dt);
        hh.d = hp.d + (hp.s.h as dt) + (lp.s.h as dt) + (dp.s.h as dt);
        m.d = (lp.s.h as dt) + (hp.s.l as dt) + (lp.s.l as dt) + (dp.s.l as dt);
        return ((hh.s.l + m.s.l) as i32);
    }
}
fn main() -> i32 {
    var x: t_be = t_be { d: 0 };
    var d1: dt = (268435456 as dt) * ((65536 as dt) * (65536 as dt)) + ((57344 as dt) * (65536 as dt));
    var d2: dt = ((57344 as dt) * (65536 as dt)) * ((65536 as dt) * (65536 as dt)) + ((268435456 as dt) * (65536 as dt));
    var arg: dt = (65536 as dt) * (65536 as dt);
    unsafe {
        x.s.h = (268435456 as st);
        x.s.l = (57344 as st) * (65536 as st);
        if (x.d == d1 && f_be(t_be { d: arg }, t_be { d: arg }) != -1) {
            abort();
        }
        if (x.d == d2 && f_le(t_le { d: arg }, t_le { d: arg }) != -1) {
            abort();
        }
    }
    exit(0);
    return 0;
}
