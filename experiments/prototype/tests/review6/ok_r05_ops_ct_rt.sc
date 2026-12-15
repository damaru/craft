// R6-05 (spec 7.1, Q35): << >> & | ^ ~ at all eight widths agree at compile time and at run time.
// The compile-time value comes from comptime fn (the VM); the run-time value from argc (1 when run).
comptime fn ct_i8() -> i32 {
    var x: i8 = 91;
    var y: i8 = 15;
    var s: i32 = 0;
    s = s ^ ((x << 3) as i32);
    s = s ^ ((x >> 2) as i32);
    s = s ^ ((x & y) as i32);
    s = s ^ ((x | y) as i32);
    s = s ^ ((x ^ y) as i32);
    s = s ^ ((~x) as i32);
    return s;
}

fn rt_i8(argc: i32) -> i32 {
    var x: i8 = (argc + 90) as i8;
    var y: i8 = (argc + 14) as i8;
    var s: i32 = 0;
    s = s ^ ((x << 3) as i32);
    s = s ^ ((x >> 2) as i32);
    s = s ^ ((x & y) as i32);
    s = s ^ ((x | y) as i32);
    s = s ^ ((x ^ y) as i32);
    s = s ^ ((~x) as i32);
    return s;
}

comptime fn ct_i16() -> i32 {
    var x: i16 = 91;
    var y: i16 = 15;
    var s: i32 = 0;
    s = s ^ ((x << 3) as i32);
    s = s ^ ((x >> 2) as i32);
    s = s ^ ((x & y) as i32);
    s = s ^ ((x | y) as i32);
    s = s ^ ((x ^ y) as i32);
    s = s ^ ((~x) as i32);
    return s;
}

fn rt_i16(argc: i32) -> i32 {
    var x: i16 = (argc + 90) as i16;
    var y: i16 = (argc + 14) as i16;
    var s: i32 = 0;
    s = s ^ ((x << 3) as i32);
    s = s ^ ((x >> 2) as i32);
    s = s ^ ((x & y) as i32);
    s = s ^ ((x | y) as i32);
    s = s ^ ((x ^ y) as i32);
    s = s ^ ((~x) as i32);
    return s;
}

comptime fn ct_i32() -> i32 {
    var x: i32 = 91;
    var y: i32 = 15;
    var s: i32 = 0;
    s = s ^ (x << 3);
    s = s ^ (x >> 2);
    s = s ^ (x & y);
    s = s ^ (x | y);
    s = s ^ (x ^ y);
    s = s ^ (~x);
    return s;
}

fn rt_i32(argc: i32) -> i32 {
    var x: i32 = argc + 90;
    var y: i32 = argc + 14;
    var s: i32 = 0;
    s = s ^ (x << 3);
    s = s ^ (x >> 2);
    s = s ^ (x & y);
    s = s ^ (x | y);
    s = s ^ (x ^ y);
    s = s ^ (~x);
    return s;
}

comptime fn ct_i64() -> i64 {
    var x: i64 = 91;
    var y: i64 = 15;
    var s: i64 = 0;
    s = s ^ (x << 3);
    s = s ^ (x >> 2);
    s = s ^ (x & y);
    s = s ^ (x | y);
    s = s ^ (x ^ y);
    s = s ^ (~x);
    return s;
}

fn rt_i64(argc: i32) -> i64 {
    var x: i64 = (argc + 90) as i64;
    var y: i64 = (argc + 14) as i64;
    var s: i64 = 0;
    s = s ^ (x << 3);
    s = s ^ (x >> 2);
    s = s ^ (x & y);
    s = s ^ (x | y);
    s = s ^ (x ^ y);
    s = s ^ (~x);
    return s;
}

comptime fn ct_u8() -> u8 {
    var x: u8 = 91;
    var y: u8 = 15;
    var s: u8 = 0;
    s = s ^ (x << 3);
    s = s ^ (x >> 2);
    s = s ^ (x & y);
    s = s ^ (x | y);
    s = s ^ (x ^ y);
    s = s ^ (~x);
    return s;
}

fn rt_u8(argc: i32) -> u8 {
    var x: u8 = (argc + 90) as u8;
    var y: u8 = (argc + 14) as u8;
    var s: u8 = 0;
    s = s ^ (x << 3);
    s = s ^ (x >> 2);
    s = s ^ (x & y);
    s = s ^ (x | y);
    s = s ^ (x ^ y);
    s = s ^ (~x);
    return s;
}

comptime fn ct_u16() -> u16 {
    var x: u16 = 91;
    var y: u16 = 15;
    var s: u16 = 0;
    s = s ^ (x << 3);
    s = s ^ (x >> 2);
    s = s ^ (x & y);
    s = s ^ (x | y);
    s = s ^ (x ^ y);
    s = s ^ (~x);
    return s;
}

fn rt_u16(argc: i32) -> u16 {
    var x: u16 = (argc + 90) as u16;
    var y: u16 = (argc + 14) as u16;
    var s: u16 = 0;
    s = s ^ (x << 3);
    s = s ^ (x >> 2);
    s = s ^ (x & y);
    s = s ^ (x | y);
    s = s ^ (x ^ y);
    s = s ^ (~x);
    return s;
}

comptime fn ct_u32() -> u32 {
    var x: u32 = 91;
    var y: u32 = 15;
    var s: u32 = 0;
    s = s ^ (x << 3);
    s = s ^ (x >> 2);
    s = s ^ (x & y);
    s = s ^ (x | y);
    s = s ^ (x ^ y);
    s = s ^ (~x);
    return s;
}

fn rt_u32(argc: i32) -> u32 {
    var x: u32 = (argc + 90) as u32;
    var y: u32 = (argc + 14) as u32;
    var s: u32 = 0;
    s = s ^ (x << 3);
    s = s ^ (x >> 2);
    s = s ^ (x & y);
    s = s ^ (x | y);
    s = s ^ (x ^ y);
    s = s ^ (~x);
    return s;
}

comptime fn ct_u64() -> u64 {
    var x: u64 = 91;
    var y: u64 = 15;
    var s: u64 = 0;
    s = s ^ (x << 3);
    s = s ^ (x >> 2);
    s = s ^ (x & y);
    s = s ^ (x | y);
    s = s ^ (x ^ y);
    s = s ^ (~x);
    return s;
}

fn rt_u64(argc: i32) -> u64 {
    var x: u64 = (argc + 90) as u64;
    var y: u64 = (argc + 14) as u64;
    var s: u64 = 0;
    s = s ^ (x << 3);
    s = s ^ (x >> 2);
    s = s ^ (x & y);
    s = s ^ (x | y);
    s = s ^ (x ^ y);
    s = s ^ (~x);
    return s;
}

fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    const c8: i32 = ct_i8();
    const c16: i32 = ct_i16();
    const c32: i32 = ct_i32();
    const c64: i64 = ct_i64();
    const cu8: u8 = ct_u8();
    const cu16: u16 = ct_u16();
    const cu32: u32 = ct_u32();
    const cu64: u64 = ct_u64();
    if c8 != rt_i8(argc) { return 1; }
    if c16 != rt_i16(argc) { return 2; }
    if c32 != rt_i32(argc) { return 3; }
    if c64 != rt_i64(argc) { return 4; }
    if cu8 != rt_u8(argc) { return 5; }
    if cu16 != rt_u16(argc) { return 6; }
    if cu32 != rt_u32(argc) { return 7; }
    if cu64 != rt_u64(argc) { return 8; }
    return 0;
}
