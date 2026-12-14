// source: refs/rust/src/llvm-project/clang/test/Sema/implicit-int-conversion-on-int.c
// tags: sema
// review: fixed test_char returns the real c_char negation and main checks it
// c-note: upstream is -verify with two configs (default warns on the four
// narrow negation conversions, -Wno-implicit-int-conversion-on-negation is
// silent); SafeC has no such warning and no implicit conversions, so every
// narrowing return makes its conversion explicit. C negation of a narrow
// type promotes to int first, so each body computes in i32 and casts back
// (`r as c_short`, and `r as c_char` for test_char, which lowers on master).
// unsigned _BitInt(16) has no SafeC type and
// becomes c_ushort. main is added (the C test has none) and checks each
// negation round-trips.
fn test_char(x: c_char) -> c_char {
    var r: i32 = -(x as i32);
    return r as c_char;
}

fn test_unsigned_char(x: c_uchar) -> c_uchar {
    var r: i32 = -(x as i32);
    return r as c_uchar;
}

fn test_short(x: c_short) -> c_short {
    var r: i32 = -(x as i32);
    return r as c_short;
}

fn test_unsigned_short(x: c_ushort) -> c_ushort {
    var r: i32 = -(x as i32);
    return r as c_ushort;
}

fn test_i(x: i32) -> i32 {
    return -x;
}

fn test_ui(x: c_uint) -> c_uint {
    var r: i32 = -(x as i32);
    return r as c_uint;
}

fn test_l(x: c_long) -> c_long {
    var w: i64 = -(x as i64);
    return w as c_long;
}

fn test_ul(x: c_ulong) -> c_ulong {
    var w: i64 = -(x as i64);
    return w as c_ulong;
}

fn test_ll(x: c_longlong) -> c_longlong {
    return -x;
}

fn test_ull(x: c_ulonglong) -> c_ulonglong {
    var z: c_ulonglong = 0;
    return z - x;
}

fn test_unsigned_bit_int(x: c_ushort) -> c_ushort {
    var r: i32 = -(x as i32);
    return r as c_ushort;
}

fn test_shift_minus(i: i32) -> c_uint {
    var s: i32 = 1 << i;
    var r: i32 = -s;
    return r as c_uint;
}

fn test_shift_not(i: i32) -> c_uint {
    var s: i32 = 1 << i;
    var r: i32 = ~s;
    return r as c_uint;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if ((test_char(5) as i32) != -5) { bad += 1; }
    if ((test_unsigned_char(5) as i32) != 251) { bad += 1; }
    if ((test_short(5) as i32) != -5) { bad += 1; }
    if ((test_unsigned_short(5) as i32) != 65531) { bad += 1; }
    if (test_i(5) != -5) { bad += 1; }
    if ((test_ui(5) as i32) != -5) { bad += 1; }
    if ((test_l(5) as i32) != -5) { bad += 1; }
    if ((test_ll(5) as i32) != -5) { bad += 1; }
    if ((test_unsigned_bit_int(5) as i32) != 65531) { bad += 1; }
    if ((test_shift_minus(3) as i32) != -8) { bad += 1; }
    if ((test_shift_not(3) as i32) != -9) { bad += 1; }
    return bad;
}
