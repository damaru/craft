// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/bad.c
// tags: portable c89
// c-note: K&R parameter declaration normalised. The anonymous structs
// c-note: inside the union become named structs (h_s, si_s, ui_s);
// c-note: union writes and reads are in unsafe. The typedef name
// c-note: long_long becomes the union tag longlong_u.
struct h_s {
    h0: c_ushort,
    h1: c_ushort,
    h2: c_ushort,
    h3: c_ushort
}
struct si_s {
    low: c_long,
    high: c_long
}
struct ui_s {
    low: c_ulong,
    high: c_ulong
}
union longlong_u {
    h: h_s,
    si: si_s,
    ui: ui_s,
    sll: c_longlong,
    ull: c_ulonglong
}
fn __negdi2(u: c_longlong) -> c_longlong {
    var uu: longlong_u = longlong_u { h: h_s { h0: 0, h1: 0, h2: 0, h3: 0 }, si: si_s { low: 0, high: 0 }, ui: ui_s { low: 0, high: 0 }, sll: 0, ull: 0 };
    unsafe {
        uu.sll = u;
        uu.si.low = 0 - uu.si.low;
        if (uu.si.low == 0) {
            uu.si.high = 0 - uu.si.high;
        } else {
            uu.si.high = ~uu.si.high;
        }
        return uu.sll;
    }
}
