// q: Q83
// Unsigned wrapping (usize/u32/u64 and narrow u8/u16 promotion) survives the
// reduced casts and structured loops.
// run: 0 0 0 0 0 4294967295 4294967295 65535 255
use io = cinclude("stdio.h");

fn main() -> i32 {
    var a: usize = (0 as usize) - 1;
    a = a + 1;
    var b: u32 = 4294967295;
    b = b + 1;
    var c: u64 = 18446744073709551615;
    c = c + 1;
    var d: u8 = 255;
    d = d + 1;
    var e: u16 = 65535;
    e = e + 1;
    var f: u32 = 0;
    f = ~f;
    var g: u16 = 65535;
    var h: u8 = 255;
    io.printf("%llu %llu %llu %u %u %u %u %u %u\n",
              a as c_ulonglong, b as c_ulonglong, c as c_ulonglong,
              d as u32, e as u32, (0 as u32) - (1 as u32),
              f, g as u32, h as u32);
    return 0;
}
