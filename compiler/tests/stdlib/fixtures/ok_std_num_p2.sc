// Runtime coverage for the P2 public surface of std/num.
use n = include(std/num.sc);
use io = cinclude("stdio.h");

fn main() -> i32 {
    match n.parse_int(i32, "42") { Ok(v) => { unsafe { io.printf("i32=%d ", v); } } Err(_) => { return 1; } }
    match n.parse_int(i64, "-9223372036854775808") { Ok(v) => { unsafe { io.printf("i64min=%lld ", v as c_longlong); } } Err(_) => { return 2; } }
    match n.parse_int(u64, "18446744073709551615") { Ok(v) => { unsafe { io.printf("u64max=%llu\n", v as c_ulonglong); } } Err(_) => { return 3; } }
    match n.parse_i32("+8") { Ok(v) => { unsafe { io.printf("plus=%d ", v); } } Err(_) => { return 4; } }
    match n.parse_u32("4294967295") { Ok(v) => { unsafe { io.printf("u32=%u ", v as c_uint); } } Err(_) => { return 5; } }
    match n.parse_i64("2147483648") { Ok(v) => { unsafe { io.printf("i64=%lld ", v as c_longlong); } } Err(_) => { return 6; } }
    match n.parse_i32("2147483647") { Ok(v) => { unsafe { io.printf("i32max=%d\n", v); } } Err(_) => { return 7; } }

    match n.parse_i32("") { Err(e) => { unsafe { io.printf("e1=%d:%zu ", e.kind as i32, e.at); } } Ok(_) => { return 8; } }
    match n.parse_i32("+") { Err(e) => { unsafe { io.printf("e2=%d:%zu ", e.kind as i32, e.at); } } Ok(_) => { return 9; } }
    match n.parse_i32("12x") { Err(e) => { unsafe { io.printf("e3=%d:%zu ", e.kind as i32, e.at); } } Ok(_) => { return 10; } }
    match n.parse_i32("2147483648") { Err(e) => { unsafe { io.printf("e4=%d:%zu ", e.kind as i32, e.at); } } Ok(_) => { return 11; } }
    match n.parse_i32("-2147483649") { Err(e) => { unsafe { io.printf("e5=%d:%zu ", e.kind as i32, e.at); } } Ok(_) => { return 12; } }
    match n.parse_u32("-0") { Err(e) => { unsafe { io.printf("e6=%d:%zu ", e.kind as i32, e.at); } } Ok(_) => { return 13; } }
    match n.parse_int(i8, "-128") { Ok(v) => { unsafe { io.printf("i8=%d\n", v as i32); } } Err(_) => { return 14; } }

    match n.parse_int_radix(u32, "ff", 16) { Ok(v) => { unsafe { io.printf("r16=%u ", v as c_uint); } } Err(_) => { return 15; } }
    match n.parse_int_radix(u16, "1010", 2) { Ok(v) => { unsafe { io.printf("r2=%u ", v as c_uint); } } Err(_) => { return 16; } }
    match n.parse_int_radix(u64, "zz", 36) { Ok(v) => { unsafe { io.printf("r36=%llu ", v as c_ulonglong); } } Err(_) => { return 17; } }
    match n.parse_u64_radix("777", 8) { Ok(v) => { unsafe { io.printf("r8=%llu\n", v as c_ulonglong); } } Err(_) => { return 18; } }
    match n.parse_int_radix(i8, "-10000000", 2) { Ok(v) => { unsafe { io.printf("i8r=%d ", v as i32); } } Err(_) => { return 19; } }
    match n.parse_int_radix(u8, "2", 2) { Err(e) => { unsafe { io.printf("badr=%d:%zu ", e.kind as i32, e.at); } } Ok(_) => { return 20; } }
    match n.parse_int_radix(u8, "-1", 10) { Err(e) => { unsafe { io.printf("negr=%d:%zu\n", e.kind as i32, e.at); } } Ok(_) => { return 21; } }

    match n.try_float_to_int(i8, 127.9) { Some(v) => { unsafe { io.printf("t1=%d ", v as i32); } } None => { return 22; } }
    match n.try_float_to_int(i8, -128.9) { Some(v) => { unsafe { io.printf("t2=%d ", v as i32); } } None => { return 23; } }
    match n.try_float_to_int(i8, 128.0) { None => { unsafe { io.printf("t3=none "); } } Some(_) => { return 24; } }
    match n.try_float_to_int(i8, -0.9) { Some(v) => { unsafe { io.printf("t4=%d ", v as i32); } } None => { return 25; } }
    match n.try_float_to_int(u8, -0.9) { Some(v) => { unsafe { io.printf("t5=%d ", v as i32); } } None => { return 26; } }
    match n.try_float_to_int(u8, 256.0) { None => { unsafe { io.printf("t6=none "); } } Some(_) => { return 27; } }
    match n.try_float_to_int(u8, 0.0 / 0.0) { None => { unsafe { io.printf("t7=none "); } } Some(_) => { return 28; } }
    match n.try_float_to_int(u8, 1.0 / 0.0) { None => { unsafe { io.printf("t8=none\n"); } } Some(_) => { return 29; } }

    const s1: i8 = n.sat_float_to_int(i8, 999.0);
    const s2: i8 = n.sat_float_to_int(i8, -999.0);
    const s3: i8 = n.sat_float_to_int(i8, 0.0 / 0.0);
    const s4: u8 = n.sat_float_to_int(u8, 999.0);
    const s5: u8 = n.sat_float_to_int(u8, -5.0);
    const s6: i64 = n.sat_float_to_int(i64, 1.0 / 0.0);
    const s7: u64 = n.sat_float_to_int(u64, 0.0 / 0.0);
    const s8: i32 = n.sat_f64_to_i64(-1.0 / 0.0) as i32;
    unsafe { io.printf("sat=%d %d %d %u %u %lld %llu %d\n", s1 as i32, s2 as i32, s3 as i32, s4 as c_uint, s5 as c_uint, s6 as c_longlong, s7 as c_ulonglong, s8); }

    match n.parse_f64("0.1") { Ok(v) => { unsafe { io.printf("f1=%d ", (v == 0.1) as i32); } } Err(_) => { return 30; } }
    match n.parse_f64("1e-3") { Ok(v) => { unsafe { io.printf("f2=%d ", (v == 0.001) as i32); } } Err(_) => { return 31; } }
    match n.parse_f64("-2.5e2") { Ok(v) => { unsafe { io.printf("f3=%d ", (v == -250.0) as i32); } } Err(_) => { return 32; } }
    match n.parse_f64("inf") { Ok(v) => { unsafe { io.printf("f4=%d ", (v > 1e308) as i32); } } Err(_) => { return 33; } }
    match n.parse_f64("-INFINITY") { Ok(v) => { unsafe { io.printf("f5=%d ", (v < -1e308) as i32); } } Err(_) => { return 34; } }
    match n.parse_f64("NaN") { Ok(v) => { unsafe { io.printf("f6=%d ", (v != v) as i32); } } Err(_) => { return 35; } }
    match n.parse_f32("0.5") { Ok(v) => { unsafe { io.printf("f32a=%d ", (v == 0.5) as i32); } } Err(_) => { return 37; } }
    match n.parse_f32("-1.5e1") { Ok(v) => { unsafe { io.printf("f32b=%d\n", (v == -15.0) as i32); } } Err(_) => { return 38; } }
    match n.parse_f64("") { Err(e) => { unsafe { io.printf("fe1=%d:%zu ", e.kind as i32, e.at); } } Ok(_) => { return 39; } }
    match n.parse_f64("1e") { Err(e) => { unsafe { io.printf("fe2=%d:%zu ", e.kind as i32, e.at); } } Ok(_) => { return 40; } }
    match n.parse_f64("0x10") { Err(e) => { unsafe { io.printf("fe3=%d:%zu ", e.kind as i32, e.at); } } Ok(_) => { return 41; } }
    match n.parse_f64(" 1") { Err(e) => { unsafe { io.printf("fe4=%d:%zu ", e.kind as i32, e.at); } } Ok(_) => { return 42; } }
    match n.parse_f64("1.2.3") { Err(e) => { unsafe { io.printf("fe5=%d:%zu\n", e.kind as i32, e.at); } } Ok(_) => { return 43; } }
    return 0;
}
