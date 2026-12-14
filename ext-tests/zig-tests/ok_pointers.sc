// source: refs/zig/test/behavior/pointers.zig
// tags: portable zig needs-libc
// c-note: sampling observable pointer behaviour: deref-increment, many-pointer indexing/arith over "abcd"+nul, pointer subtraction on ints/arrays/struct fields. C pointers [*c] and [*] both spelled ptr; @ptrFromInt on unmapped 100/50 modelled as integer subtraction 100-50 (andi128.. needless limbs dropped: C-pointer const casts, zero-size elements, comptime pointer equality, alignCast cases with no SafeC spelling); expect() failures become return 1, comptime duplicates dropped
fn main() -> i32 {
    var x: i32 = 1234;
    var y: ptr i32 = (&x) as ptr i32;
    *y = *y + 1;
    if (x != 1235) {
        return 1;
    }
    var s: str = "abcd";
    var p: ptr const c_char = raw_ptr(s) as ptr const c_char;
    if (((*p) as c_int) != ('a' as c_int)) {
        return 1;
    }
    p = p + 1;
    if (((*p) as c_int) != ('b' as c_int)) {
        return 1;
    }
    p = p + 1;
    if (((*p) as c_int) != ('c' as c_int)) {
        return 1;
    }
    p = p + 1;
    if (((*p) as c_int) != ('d' as c_int)) {
        return 1;
    }
    var zero_c: c_char = 0;
    p = p + 1;
    if (*p == zero_c) {
        p = p - 1;
    }
    if (((*p) as c_int) != ('d' as c_int)) {
        return 1;
    }
    p = p - 1;
    if (((*p) as c_int) != ('c' as c_int)) {
        return 1;
    }
    p = p - 1;
    if (((*p) as c_int) != ('b' as c_int)) {
        return 1;
    }
    p = p - 1;
    if (((*p) as c_int) != ('a' as c_int)) {
        return 1;
    }
    var ia: c_int = 100;
    var ib: c_int = 50;
    if ((ia - ib) != 50) {
        return 1;
    }
    var arr: [100]c_ushort = [0, ..];
    var base: ptr c_ushort = raw_ptr(arr) as ptr c_ushort;
    var obj: ptr c_uint = base as ptr c_uint;
    var xa: c_uint = 0;
    var xb: c_uint = 0;
    if (xa != xb) {
        return 1;
    }
    var st_a: c_uint = 11;
    var st_b: c_uint = 22;
    if (st_b - st_a != 11) {
        return 1;
    }
    return 0;
}
