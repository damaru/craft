// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/920501-23.c
// tags: portable c89 gcc-ext
// c-note: dg -std=gnu89 line dropped. K&R definitions normalised to
// c-note: typed parameters (implicit i32 where undeclared). Typedefs
// c-note: qi/hi/si/di become qi_t/hi_t/si_t/di_t aliases. *p++ and
// c-note: *++p are sequenced inside unsafe. inc_overlap casts p
// c-note: through ptr ptr di_t and adds 4 to the i32 representation,
// c-note: as in C. move_di assigns through the di_t value of p.
type qi_t = c_uchar;
type hi_t = c_ushort;
type si_t = c_ulong;
type di_t = c_ulonglong;
fn subi(a: i32) -> i32 {
    return 100 - a;
}
fn add(a: i32, b: i32) -> i32 {
    return a + b;
}
fn mul(a: i32) -> i32 {
    return 85 * a;
}
fn memshift(var p: ptr c_uint) -> c_uint {
    var x: c_uint = 0;
    while (true) {
        unsafe {
            x = (*p) >> 16;
            p = p + 1;
        }
        if (x != 0) {
            return x;
        }
    }
    return 0;
}
fn ldw(xp: ptr si_t) -> si_t {
    var r: si_t = 0;
    unsafe {
        r = xp[4];
    }
    return r;
}
fn ldws_m(var xp: ptr si_t) -> si_t {
    var x: si_t = 0;
    while (true) {
        unsafe {
            x = xp[3];
            xp = xp + 3;
        }
        if (x == 0) {
            break;
        }
    }
    return x;
}
fn postinc_si(var p: ptr si_t) -> si_t {
    var x: si_t = 0;
    while (true) {
        unsafe {
            x = *p;
            p = p + 1;
        }
        if (x != 0) {
            return x;
        }
    }
    return 0;
}
fn preinc_si(var p: ptr si_t) -> si_t {
    var x: si_t = 0;
    while (true) {
        unsafe {
            p = p + 1;
            x = *p;
        }
        if (x != 0) {
            return x;
        }
    }
    return 0;
}
fn postinc_di(var p: ptr di_t) -> di_t {
    var x: di_t = 0;
    while (true) {
        unsafe {
            x = *p;
            p = p + 1;
        }
        if (x != 0) {
            return x;
        }
    }
    return 0;
}
fn preinc_di(var p: ptr di_t) -> di_t {
    var x: di_t = 0;
    while (true) {
        unsafe {
            p = p + 1;
            x = *p;
        }
        if (x != 0) {
            return x;
        }
    }
    return 0;
}
fn inc_overlap(pin: ptr di_t, a: i32) -> i32 {
    var p: ptr di_t = pin;
    var cond: bool = false;
    while (true) {
        unsafe {
            var pp: ptr ptr di_t = p as ptr ptr di_t;
            p = *pp;
            var ia: i32 = p as i32;
            p = (ia + 4) as ptr di_t;
            cond = (*p) != (0 as di_t);
        }
        if (!cond) {
            break;
        }
    }
    return 0;
}
fn move_di(pin: ptr di_t, p2in: ptr di_t) -> di_t {
    var p: ptr di_t = pin;
    var p2: ptr di_t = p2in;
    var x: di_t = 0;
    var pp: ptr di_t = null;
    var r: di_t = 0;
    unsafe {
        x = p as di_t;
        pp = x as ptr di_t;
        p2 = pp[1] as ptr di_t;
        r = p2[1];
    }
    return r;
}
