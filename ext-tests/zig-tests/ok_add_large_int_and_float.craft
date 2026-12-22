// source: refs/zig/test/errors/add_large_int_and_float
// tags: portable zig
// c-note: peer-type resolution failure for int too large for float modelled with f64/c_ulonglong values; must-fit limbs add, too-large limbs are Zig errors dropped with this note
fn main() -> i32 {
    var i: c_ulonglong = 0;
    var f: f64 = 0.0;
    var r: f64 = 0.0;
    r = f + (i as f64);
    r = (i as f64) + f;
    if (r != 0.0) {
        return 1;
    }
    var big: c_ulonglong = 9007199254740991;
    i = big;
    r = f + (i as f64);
    var ef: f64 = 9007199254740991.0;
    if (r != ef) {
        return 1;
    }
    return 0;
}
