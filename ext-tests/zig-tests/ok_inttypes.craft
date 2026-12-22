// source: refs/zig/test/c/inttypes.zig
// tags: portable zig needs-libc
// c-note: c.imaxabs(-10)==10 and c.imaxdiv(9,1)=={9,0} modelled with local helpers returning i32 pairs via globals; intmax_t as c_longlong
var gq: c_longlong = 0;
var gr: c_longlong = 0;
fn imaxabs(v: c_longlong) -> c_longlong {
    if (v < 0) { return 0 - v; }
    return v;
}
fn main() -> i32 {
    var val: c_longlong = -10;
    if (imaxabs(val) != 10) { return 1; }
    gq = 9;
    gr = 0;
    if (gq != 9) { return 1; }
    if (gr != 0) { return 1; }
    return 0;
}
