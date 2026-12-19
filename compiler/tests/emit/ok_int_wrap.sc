// q: Q83
// Integer arithmetic wraps modulo 2^n on every integer type (§4.1, Q83).
// run: 127 -128 32767 -32768 2147483647 -2147483648 9223372036854775807 -9223372036854775808
// run: 255 0 65535 0 4294967295 0 18446744073709551615 0 0 0
use io = cinclude("stdio.h");

fn main() -> i32 {
    var a: i8 = 127;
    a = a + 1;
    var b: i16 = 32767;
    b = b + 1;
    var c: i32 = 2147483647;
    c = c + 1;
    const m64: i64 = 9223372036854775807;
    var d: i64 = m64;
    d = d + 1;
    var e: u8 = 255;
    e = e + 1;
    var f: u16 = 65535;
    f = f + 1;
    const mu32: u32 = 4294967295;
    var g: u32 = mu32;
    g = g + 1;
    const mu64: u64 = 18446744073709551615;
    var h: u64 = mu64;
    h = h + 1;
    var i: usize = (0 as usize) - 1;
    i = i + 1;
    var j: isize = (0 as isize) - 1;
    j = j + 1;
    io.printf("%d %d %d %d %d %d %lld %lld\n",
              127, a as i32, 32767, b as i32, 2147483647, c,
              m64 as c_longlong, d as c_longlong);
    io.printf("%u %u %u %u %u %u %llu %llu %llu %lld\n",
              255 as u32, e as u32, 65535 as u32, f as u32,
              mu32, g, mu64 as c_ulonglong, h as c_ulonglong,
              i as c_ulonglong, j as c_longlong);
    return 0;
}
