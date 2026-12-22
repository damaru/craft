// mode: run
// exit: 254
// q: Q83
// Widening casts of integer literals type the literal at the target integer
// type when it fits (instead of defaulting to i32 first).
const A: c_ulong = 0xffffffff as c_ulong;
const B: c_longlong = 9223372036854775807 as c_longlong;
const C: u64 = 4294967295 as u64;

fn main() -> i32 {
    var x: i32 = -1 as i32;
    var y: u32 = -1 as u32;
    var z: u8 = 300 as u8;
    return ((A as i32) & 0) + ((B as i32) & 0) + ((C as i32) & 0) + x + (y as i32) + (z as i32) - (z as i32);
}
