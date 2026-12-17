// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr39100.c
// tags: portable c89 needs-libc gcc-ext
// c-note: EP/CP typedef pointers become ptr E_s / ptr C_s; struct
// c-note: tags are suffixed _s so they do not collide with values.
// c-note: Pointer-parameter locals are copied to var locals (E003);
// c-note: field accesses through pointers and &((*pa)->n) address
// c-note: formation are in unsafe. __builtin_abort becomes abort and
// c-note: __attribute__((noinline)) is dropped.
extern "C" {
    fn abort() -> void;
}
struct E_s {
    p: i32,
    n: ptr E_s
}
struct C_s {
    x: ptr E_s,
    cn: c_short,
    cp: c_short
}
fn foo(h: ptr C_s, x: ptr E_s) -> ptr C_s {
    var hp: ptr C_s = h;
    var xp: ptr E_s = x;
    var pl: ptr E_s = null;
    var pa: ptr ptr E_s = (&pl) as ptr ptr E_s;
    var nl: ptr E_s = null;
    var na: ptr ptr E_s = (&nl) as ptr ptr E_s;
    var n: ptr E_s = null;
    var xp_nonnull: i32 = 0;
    unsafe {
        xp_nonnull = (xp != null) as i32;
    }
    while (xp_nonnull != 0) {
        var pv: i32 = 0;
        unsafe {
            n = (*xp).n;
            pv = (*xp).p;
        }
        if ((pv & 1) == 1) {
            unsafe {
                (*hp).cp = (((*hp).cp as i32) + 1) as c_short;
                *pa = xp;
                pa = (&((**pa).n)) as ptr ptr E_s;
            }
        } else {
            unsafe {
                (*hp).cn = (((*hp).cn as i32) + 1) as c_short;
                *na = xp;
                na = (&((**na).n)) as ptr ptr E_s;
            }
        }
        xp = n;
        unsafe {
            xp_nonnull = (xp != null) as i32;
        }
    }
    unsafe {
        *pa = nl;
        *na = null;
        (*hp).x = pl;
    }
    return h;
}
fn main() -> i32 {
    var c: C_s = C_s { x: null, cn: 0, cp: 0 };
    var e: [2]E_s = [E_s { p: 0, n: null }, E_s { p: 1, n: null }];
    var e1p: ptr E_s = (&e[1]) as ptr E_s;
    e[0].n = e1p;
    foo((&c) as ptr C_s, (&e[0]) as ptr E_s);
    if ((c.cn as i32) != 1 || (c.cp as i32) != 1) {
        abort();
    }
    if (c.x != e1p) {
        abort();
    }
    var e0p: ptr E_s = (&e[0]) as ptr E_s;
    if (e[1].n != e0p) {
        abort();
    }
    if (e[0].n != null) {
        abort();
    }
    return 0;
}
