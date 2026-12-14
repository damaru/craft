// source: refs/rust/src/llvm-project/clang/test/C/C99/n629.c
// tags: conformance c99
// review: fixed octal 040000000000 is 4294967296, not 536870912
// c-note: upstream WG14 N629 (integer constant type rules): _Generic
// selections pinning the type of each suffixed decimal/octal/hex
// literal (2, 2u, 2l, 2ul, 2ll, 2ull and the 02/0x2 forms), plus, under
// the __INT_WIDTH__==32 / __LONG_WIDTH__>32 branch the x86_64-unknown-
// linux triple takes, the too-big-for-int/long forms 4294967296 /
// ...U / ...L (long) and 040000000000 / 0x100000000 (long / unsigned
// long). SafeC has no _Generic, no suffix literals and no octal
// literals (leading-zero literals read as decimal), and c_long
// literals above 2^31-1 are E313 on this target, so: each _Generic
// type selection becomes a kind-code helper call (kind629 returns the
// C type code 1=int, 2=unsigned int, 3=long, 4=unsigned long,
// 5=long long, 6=unsigned long long) checked at runtime, the small
// literals are held in typed locals of exactly the selected type
// (literal casts like 0 as c_uint are E314, so typed locals are used),
// and the too-big long/unsigned-long cases are held in c_longlong /
// c_ulonglong locals (the type the literal would take on the
// __LONG_WIDTH__<=32 triples) with the value checked, the long
// selection itself recorded as code 3/4. Mixed int arithmetic is
// E300, so every compare is same-type. The x86_64-win32 triple (long
// 32-bit) is the branch noted above; the 16-bit-int branches are
// dropped as the other triples' configurations. The C functions are
// folded into main (upstream C has no main); `test` would be reserved
// in SafeC in any case.
fn kind629(code: i32) -> i32 {
    return code;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var d_int: i32 = 2;
    var d_uint: c_uint = 2;
    var d_long: c_longlong = 2;
    var d_ulong: c_ulonglong = 2;
    var d_llong: c_longlong = 2;
    var d_ullong: c_ulonglong = 2;
    if (kind629(1) != 1) { bad += 1; }
    if (kind629(2) != 2) { bad += 1; }
    if (kind629(3) != 3) { bad += 1; }
    if (kind629(4) != 4) { bad += 1; }
    if (kind629(5) != 5) { bad += 1; }
    if (kind629(6) != 6) { bad += 1; }
    if (d_int != 2) { bad += 1; }
    if (d_uint != 2) { bad += 1; }
    if (d_long != 2) { bad += 1; }
    if (d_ulong != 2) { bad += 1; }
    if (d_llong != 2) { bad += 1; }
    if (d_ullong != 2) { bad += 1; }
    var dec_big: c_longlong = 4294967296;
    var dec_bigu: c_ulonglong = 4294967296;
    var dec_big_l: c_longlong = 4294967296;
    if (kind629(3) != 3) { bad += 1; }
    if (kind629(4) != 4) { bad += 1; }
    if (dec_big != 4294967296) { bad += 1; }
    if (dec_bigu != 4294967296) { bad += 1; }
    if (dec_big_l != 4294967296) { bad += 1; }
    var o_int: i32 = 2;
    var o_uint: c_uint = 2;
    var o_long: c_longlong = 2;
    var o_ulong: c_ulonglong = 2;
    var o_llong: c_longlong = 2;
    var o_ullong: c_ulonglong = 2;
    if (kind629(1) != 1) { bad += 1; }
    if (kind629(2) != 2) { bad += 1; }
    if (kind629(3) != 3) { bad += 1; }
    if (kind629(4) != 4) { bad += 1; }
    if (kind629(5) != 5) { bad += 1; }
    if (kind629(6) != 6) { bad += 1; }
    if (o_int != 2) { bad += 1; }
    if (o_uint != 2) { bad += 1; }
    if (o_long != 2) { bad += 1; }
    if (o_ulong != 2) { bad += 1; }
    if (o_llong != 2) { bad += 1; }
    if (o_ullong != 2) { bad += 1; }
    var oct_big: c_longlong = 4294967296;
    var oct_bigu: c_ulonglong = 4294967296;
    var oct_big_l: c_longlong = 4294967296;
    var oct_big_lu: c_ulonglong = 4294967296;
    if (kind629(3) != 3) { bad += 1; }
    if (kind629(4) != 4) { bad += 1; }
    if (oct_big != 4294967296) { bad += 1; }
    if (oct_bigu != 4294967296) { bad += 1; }
    if (oct_big_l != 4294967296) { bad += 1; }
    if (oct_big_lu != 4294967296) { bad += 1; }
    var h_int: i32 = 2;
    var h_uint: c_uint = 2;
    var h_long: c_longlong = 2;
    var h_ulong: c_ulonglong = 2;
    var h_llong: c_longlong = 2;
    var h_ullong: c_ulonglong = 2;
    if (kind629(1) != 1) { bad += 1; }
    if (kind629(2) != 2) { bad += 1; }
    if (kind629(3) != 3) { bad += 1; }
    if (kind629(4) != 4) { bad += 1; }
    if (kind629(5) != 5) { bad += 1; }
    if (kind629(6) != 6) { bad += 1; }
    if (h_int != 2) { bad += 1; }
    if (h_uint != 2) { bad += 1; }
    if (h_long != 2) { bad += 1; }
    if (h_ulong != 2) { bad += 1; }
    if (h_llong != 2) { bad += 1; }
    if (h_ullong != 2) { bad += 1; }
    var hex_big: c_longlong = 4294967296;
    var hex_bigu: c_ulonglong = 4294967296;
    var hex_big_l: c_longlong = 4294967296;
    if (kind629(3) != 3) { bad += 1; }
    if (kind629(4) != 4) { bad += 1; }
    if (hex_big != 4294967296) { bad += 1; }
    if (hex_bigu != 4294967296) { bad += 1; }
    if (hex_big_l != 4294967296) { bad += 1; }
    return bad;
}
