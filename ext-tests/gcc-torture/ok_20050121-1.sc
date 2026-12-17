// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20050121-1.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: the T macro is expanded by hand for its eight types. _Complex
// c-note: types and __real/__imag__ have no SafeC spelling; each complex
// c-note: type becomes a struct with re/im fields, long double maps to
// c-note: f64, and the pure attribute is dropped. The macro variable
// c-note: named var is renamed v1-v8 per type.
extern "C" {
    fn abort() -> void;
}
struct CpxFl { re: f32, im: f32 }
struct CpxDb { re: f64, im: f64 }
struct CpxLd { re: f64, im: f64 }
struct CpxCh { re: c_char, im: c_char }
struct CpxSh { re: c_short, im: c_short }
struct CpxIn { re: i32, im: i32 }
struct CpxLo { re: c_long, im: c_long }
struct CpxLl { re: c_longlong, im: c_longlong }
fn foo_fl(x: i32) -> CpxFl {
    var r: CpxFl = CpxFl { re: 0.0 as f32, im: 0.0 as f32 };
    r.re = (x as f32) + (1.0 as f32);
    r.im = (x as f32) - (1.0 as f32);
    return r;
}
fn bar_fl(x: ptr f32) -> void {
    var tmp: CpxFl = foo_fl(5);
    unsafe {
        *x = tmp.re;
    }
}
fn baz_fl(x: ptr f32) -> void {
    var tmp: CpxFl = foo_fl(5);
    unsafe {
        *x = tmp.im;
    }
}
fn foo_db(x: i32) -> CpxDb {
    var r: CpxDb = CpxDb { re: 0.0, im: 0.0 };
    r.re = (x as f64) + 1.0;
    r.im = (x as f64) - 1.0;
    return r;
}
fn bar_db(x: ptr f64) -> void {
    var tmp: CpxDb = foo_db(5);
    unsafe {
        *x = tmp.re;
    }
}
fn baz_db(x: ptr f64) -> void {
    var tmp: CpxDb = foo_db(5);
    unsafe {
        *x = tmp.im;
    }
}
fn foo_ld(x: i32) -> CpxLd {
    var r: CpxLd = CpxLd { re: 0.0, im: 0.0 };
    r.re = (x as f64) + 1.0;
    r.im = (x as f64) - 1.0;
    return r;
}
fn bar_ld(x: ptr f64) -> void {
    var tmp: CpxLd = foo_ld(5);
    unsafe {
        *x = tmp.re;
    }
}
fn baz_ld(x: ptr f64) -> void {
    var tmp: CpxLd = foo_ld(5);
    unsafe {
        *x = tmp.im;
    }
}
fn foo_ch(x: i32) -> CpxCh {
    var r: CpxCh = CpxCh { re: 0 as c_char, im: 0 as c_char };
    r.re = ((x + 1) as c_char);
    r.im = ((x - 1) as c_char);
    return r;
}
fn bar_ch(x: ptr c_char) -> void {
    var tmp: CpxCh = foo_ch(5);
    unsafe {
        *x = tmp.re;
    }
}
fn baz_ch(x: ptr c_char) -> void {
    var tmp: CpxCh = foo_ch(5);
    unsafe {
        *x = tmp.im;
    }
}
fn foo_sh(x: i32) -> CpxSh {
    var r: CpxSh = CpxSh { re: 0 as c_short, im: 0 as c_short };
    r.re = ((x + 1) as c_short);
    r.im = ((x - 1) as c_short);
    return r;
}
fn bar_sh(x: ptr c_short) -> void {
    var tmp: CpxSh = foo_sh(5);
    unsafe {
        *x = tmp.re;
    }
}
fn baz_sh(x: ptr c_short) -> void {
    var tmp: CpxSh = foo_sh(5);
    unsafe {
        *x = tmp.im;
    }
}
fn foo_in(x: i32) -> CpxIn {
    var r: CpxIn = CpxIn { re: 0, im: 0 };
    r.re = x + 1;
    r.im = x - 1;
    return r;
}
fn bar_in(x: ptr i32) -> void {
    var tmp: CpxIn = foo_in(5);
    unsafe {
        *x = tmp.re;
    }
}
fn baz_in(x: ptr i32) -> void {
    var tmp: CpxIn = foo_in(5);
    unsafe {
        *x = tmp.im;
    }
}
fn foo_lo(x: i32) -> CpxLo {
    var r: CpxLo = CpxLo { re: 0 as c_long, im: 0 as c_long };
    r.re = ((x as c_long) + (1 as c_long));
    r.im = ((x as c_long) - (1 as c_long));
    return r;
}
fn bar_lo(x: ptr c_long) -> void {
    var tmp: CpxLo = foo_lo(5);
    unsafe {
        *x = tmp.re;
    }
}
fn baz_lo(x: ptr c_long) -> void {
    var tmp: CpxLo = foo_lo(5);
    unsafe {
        *x = tmp.im;
    }
}
fn foo_ll(x: i32) -> CpxLl {
    var r: CpxLl = CpxLl { re: 0 as c_longlong, im: 0 as c_longlong };
    r.re = ((x as c_longlong) + (1 as c_longlong));
    r.im = ((x as c_longlong) - (1 as c_longlong));
    return r;
}
fn bar_ll(x: ptr c_longlong) -> void {
    var tmp: CpxLl = foo_ll(5);
    unsafe {
        *x = tmp.re;
    }
}
fn baz_ll(x: ptr c_longlong) -> void {
    var tmp: CpxLl = foo_ll(5);
    unsafe {
        *x = tmp.im;
    }
}
fn main() -> i32 {
    var v1: f32 = 0.0 as f32;
    bar_fl((&v1) as ptr f32);
    if (v1 != (6.0 as f32)) {
        abort();
    }
    v1 = 0.0 as f32;
    baz_fl((&v1) as ptr f32);
    if (v1 != (4.0 as f32)) {
        abort();
    }
    var v2: f64 = 0.0;
    bar_db((&v2) as ptr f64);
    if (v2 != (6.0)) {
        abort();
    }
    v2 = 0.0;
    baz_db((&v2) as ptr f64);
    if (v2 != (4.0)) {
        abort();
    }
    var v3: f64 = 0.0;
    bar_ld((&v3) as ptr f64);
    if (v3 != (6.0)) {
        abort();
    }
    v3 = 0.0;
    baz_ld((&v3) as ptr f64);
    if (v3 != (4.0)) {
        abort();
    }
    var v4: c_char = 0 as c_char;
    bar_ch((&v4) as ptr c_char);
    if (v4 != (6 as c_char)) {
        abort();
    }
    v4 = 0 as c_char;
    baz_ch((&v4) as ptr c_char);
    if (v4 != (4 as c_char)) {
        abort();
    }
    var v5: c_short = 0 as c_short;
    bar_sh((&v5) as ptr c_short);
    if (v5 != (6 as c_short)) {
        abort();
    }
    v5 = 0 as c_short;
    baz_sh((&v5) as ptr c_short);
    if (v5 != (4 as c_short)) {
        abort();
    }
    var v6: i32 = 0;
    bar_in((&v6) as ptr i32);
    if (v6 != (6)) {
        abort();
    }
    v6 = 0;
    baz_in((&v6) as ptr i32);
    if (v6 != (4)) {
        abort();
    }
    var v7: c_long = 0 as c_long;
    bar_lo((&v7) as ptr c_long);
    if (v7 != (6 as c_long)) {
        abort();
    }
    v7 = 0 as c_long;
    baz_lo((&v7) as ptr c_long);
    if (v7 != (4 as c_long)) {
        abort();
    }
    var v8: c_longlong = 0 as c_longlong;
    bar_ll((&v8) as ptr c_longlong);
    if (v8 != (6 as c_longlong)) {
        abort();
    }
    v8 = 0 as c_longlong;
    baz_ll((&v8) as ptr c_longlong);
    if (v8 != (4 as c_longlong)) {
        abort();
    }
    return 0;
}
