// source: refs/zig/test/behavior/truncate.zig
// tags: portable zig
// c-note: @truncate modelled with typed vars and wrapping casts; >128-bit and vector cases dropped (no SafeC counterpart), kept: truncate(9999)->u16 9999, truncate(-21555)->u16 0xabcd, truncate(-65537)->i16 -1
fn main() -> i32 {
    var a: i32 = 9999;
    var x: c_ushort = a as c_ushort;
    if ((x as i32) != 9999) { return 1; }
    var b: i32 = -21555;
    var y: c_ushort = b as c_ushort;
    if ((y as i32) != 43981) { return 1; }
    var c: i32 = -65537;
    var z: c_short = c as c_short;
    if ((z as i32) != -1) { return 1; }
    var d: c_uchar = 2;
    var zz: c_uchar = 0;
    if (zz != 0) { return 1; }
    return 0;
}
