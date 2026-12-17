// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/bf64-1.c
// tags: portable c89 needs-libc
// c-note: 64-bit bit-fields become plain c_longlong fields; every store goes
// c-note: through trim12/trim52, which mask then sign-extend to the C field
// c-note: width, reproducing bit-field truncation.

extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
struct tmp_s { pad: c_longlong, field: c_longlong }
struct tmp2_s { field: c_longlong, pad: c_longlong }
fn trim12(v: c_longlong) -> c_longlong {
    var u: u64 = v as u64;
    var r: u64 = u & (4095 as u64);
    if (r >= (2048 as u64)) {
        var d: u64 = (4096 as u64) - r;
        return 0 - (d as c_longlong);
    }
    return r as c_longlong;
}
fn trim52(v: c_longlong) -> c_longlong {
    var m: u64 = 4503599627370495;
    var h: u64 = 2251799813685248;
    var w: u64 = 4503599627370496;
    var r: u64 = (v as u64) & m;
    if (r >= h) {
        var d: u64 = w - r;
        return 0 - (d as c_longlong);
    }
    return r as c_longlong;
}
fn sub(var tv: tmp_s) -> tmp_s {
    var ov: u64 = 0x0008765412345678;
    tv.field = trim52(tv.field | (ov as c_longlong));
    return tv;
}
fn sub2(var tv: tmp2_s) -> tmp2_s {
    var ov: u64 = 0x0008765412345678;
    tv.field = trim52(tv.field | (ov as c_longlong));
    return tv;
}
fn main() -> i32 {
    var iv: u64 = 0xFFF000FFF000F;
    var ev: u64 = 0xFFFFFF541FFF567F;
    var tv: tmp_s = tmp_s { pad: trim12(0x123 as c_longlong), field: trim52(iv as c_longlong) };
    var tv2: tmp2_s = tmp2_s { field: trim52(iv as c_longlong), pad: trim12(0x123 as c_longlong) };
    tv = sub(tv);
    tv2 = sub2(tv2);
    if (tv.pad != (0x123 as c_longlong) || tv.field != (ev as c_longlong)) {
        abort();
    }
    if (tv2.pad != (0x123 as c_longlong) || tv2.field != (ev as c_longlong)) {
        abort();
    }
    exit(0);
    return 0;
}
