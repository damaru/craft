// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/cmpdi-1.c
// tags: portable c89 needs-libc
// c-note: K&R definitions normalised to typed c_longlong/c_ulonglong
// c-note: parameters returning i32 (T/F macros become literals 13/140).
// c-note: The args values above i32 range are built in u64 locals and
// c-note: cast; the *res++ walk becomes the resi index.

extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn feq(x: c_longlong, y: c_longlong) -> i32 {
    if (x == y) { return 13; }
    return 140;
}
fn fne(x: c_longlong, y: c_longlong) -> i32 {
    if (x != y) { return 13; }
    return 140;
}
fn flt(x: c_longlong, y: c_longlong) -> i32 {
    if (x < y) { return 13; }
    return 140;
}
fn fge(x: c_longlong, y: c_longlong) -> i32 {
    if (x >= y) { return 13; }
    return 140;
}
fn fgt(x: c_longlong, y: c_longlong) -> i32 {
    if (x > y) { return 13; }
    return 140;
}
fn fle(x: c_longlong, y: c_longlong) -> i32 {
    if (x <= y) { return 13; }
    return 140;
}
fn fltu(x: c_ulonglong, y: c_ulonglong) -> i32 {
    if (x < y) { return 13; }
    return 140;
}
fn fgeu(x: c_ulonglong, y: c_ulonglong) -> i32 {
    if (x >= y) { return 13; }
    return 140;
}
fn fgtu(x: c_ulonglong, y: c_ulonglong) -> i32 {
    if (x > y) { return 13; }
    return 140;
}
fn fleu(x: c_ulonglong, y: c_ulonglong) -> i32 {
    if (x <= y) { return 13; }
    return 140;
}
fn main() -> i32 {
    var u0: u64 = 0;
    var u1: u64 = 1;
    var u2: u64 = 0xFFFFFFFFFFFFFFFF;
    var u3: u64 = 0x7FFFFFFFFFFFFFFF;
    var u4: u64 = 0x8000000000000000;
    var u5: u64 = 0x8000000000000001;
    var u6: u64 = 0x1A3F237394D36C58;
    var u7: u64 = 0x93850E92CAAC1B04;
    var args: [8]c_longlong = [u0 as c_longlong, u1 as c_longlong, u2 as c_longlong, u3 as c_longlong, u4 as c_longlong, u5 as c_longlong, u6 as c_longlong, u7 as c_longlong];
    var cres: [640]i32 = [
        13, 140, 140, 13, 140, 13, 140, 13, 140, 13, 140, 13, 13, 140, 140,
        13, 13, 140, 140, 13, 140, 13, 140, 13, 13, 140, 13, 140, 140, 13,
        140, 13, 13, 140, 140, 13, 13, 140, 140, 13, 140, 13, 140, 13, 13,
        140, 13, 140, 140, 13, 140, 13, 140, 13, 13, 140, 13, 140, 140, 13,
        140, 13, 13, 140, 140, 13, 13, 140, 140, 13, 140, 13, 140, 13, 13,
        140, 13, 140, 140, 13, 140, 13, 140, 13, 13, 140, 140, 13, 13, 140,
        13, 140, 140, 13, 140, 13, 140, 13, 140, 13, 140, 13, 140, 13, 13,
        140, 13, 140, 140, 13, 140, 13, 13, 140, 140, 13, 13, 140, 140, 13,
        140, 13, 140, 13, 13, 140, 13, 140, 140, 13, 140, 13, 140, 13, 13,
        140, 13, 140, 140, 13, 140, 13, 13, 140, 140, 13, 13, 140, 140, 13,
        140, 13, 140, 13, 13, 140, 13, 140, 140, 13, 140, 13, 13, 140, 140,
        13, 140, 13, 13, 140, 140, 13, 13, 140, 140, 13, 140, 13, 13, 140,
        13, 140, 140, 13, 140, 13, 140, 13, 140, 13, 140, 13, 13, 140, 140,
        13, 140, 13, 13, 140, 140, 13, 140, 13, 13, 140, 140, 13, 13, 140,
        140, 13, 140, 13, 13, 140, 140, 13, 13, 140, 140, 13, 13, 140, 140,
        13, 140, 13, 13, 140, 140, 13, 140, 13, 13, 140, 140, 13, 13, 140,
        140, 13, 140, 13, 13, 140, 140, 13, 13, 140, 140, 13, 140, 13, 13,
        140, 140, 13, 13, 140, 140, 13, 140, 13, 13, 140, 13, 140, 140, 13,
        13, 140, 140, 13, 140, 13, 140, 13, 140, 13, 140, 13, 140, 13, 13,
        140, 13, 140, 140, 13, 140, 13, 140, 13, 13, 140, 13, 140, 140, 13,
        140, 13, 140, 13, 13, 140, 140, 13, 13, 140, 140, 13, 140, 13, 13,
        140, 13, 140, 140, 13, 140, 13, 13, 140, 140, 13, 140, 13, 13, 140,
        140, 13, 13, 140, 140, 13, 140, 13, 13, 140, 140, 13, 13, 140, 140,
        13, 13, 140, 140, 13, 140, 13, 13, 140, 140, 13, 140, 13, 13, 140,
        13, 140, 140, 13, 140, 13, 140, 13, 140, 13, 140, 13, 13, 140, 140,
        13, 13, 140, 140, 13, 140, 13, 13, 140, 140, 13, 140, 13, 13, 140,
        140, 13, 13, 140, 140, 13, 13, 140, 140, 13, 140, 13, 13, 140, 140,
        13, 140, 13, 13, 140, 140, 13, 13, 140, 140, 13, 140, 13, 13, 140,
        140, 13, 13, 140, 140, 13, 13, 140, 140, 13, 140, 13, 13, 140, 140,
        13, 140, 13, 13, 140, 140, 13, 140, 13, 13, 140, 140, 13, 13, 140,
        13, 140, 140, 13, 140, 13, 140, 13, 140, 13, 140, 13, 13, 140, 140,
        13, 140, 13, 13, 140, 140, 13, 13, 140, 140, 13, 13, 140, 140, 13,
        140, 13, 140, 13, 13, 140, 140, 13, 13, 140, 140, 13, 140, 13, 13,
        140, 140, 13, 13, 140, 140, 13, 140, 13, 13, 140, 13, 140, 140, 13,
        140, 13, 13, 140, 140, 13, 13, 140, 140, 13, 140, 13, 140, 13, 13,
        140, 13, 140, 140, 13, 140, 13, 140, 13, 13, 140, 13, 140, 140, 13,
        13, 140, 140, 13, 140, 13, 140, 13, 140, 13, 140, 13, 140, 13, 13,
        140, 13, 140, 140, 13, 140, 13, 13, 140, 140, 13, 140, 13, 13, 140,
        140, 13, 13, 140, 140, 13, 140, 13, 13, 140, 140, 13, 13, 140, 140,
        13, 13, 140, 140, 13, 140, 13, 13, 140, 140, 13, 140, 13, 13, 140,
        140, 13, 140, 13, 13, 140, 140, 13, 13, 140, 140, 13, 140, 13, 13,
        140, 140, 13, 13, 140, 140, 13, 13, 140, 140, 13, 140, 13, 13, 140,
        13, 140, 140, 13, 140, 13, 140, 13, 140, 13,
    ];
    var resi: i32 = 0;
    for (var i: i32 = 0; i < 8; i += 1) {
        var arg0: c_longlong = args[i as usize];
        for (var j: i32 = 0; j < 8; j += 1) {
            var arg1: c_longlong = args[j as usize];
                    if (feq(arg0, arg1) != cres[resi as usize]) { abort(); }
                    resi += 1;
                    if (fne(arg0, arg1) != cres[resi as usize]) { abort(); }
                    resi += 1;
                    if (flt(arg0, arg1) != cres[resi as usize]) { abort(); }
                    resi += 1;
                    if (fge(arg0, arg1) != cres[resi as usize]) { abort(); }
                    resi += 1;
                    if (fgt(arg0, arg1) != cres[resi as usize]) { abort(); }
                    resi += 1;
                    if (fle(arg0, arg1) != cres[resi as usize]) { abort(); }
                    resi += 1;
                    if (fltu((arg0 as c_ulonglong), (arg1 as c_ulonglong)) != cres[resi as usize]) { abort(); }
                    resi += 1;
                    if (fgeu((arg0 as c_ulonglong), (arg1 as c_ulonglong)) != cres[resi as usize]) { abort(); }
                    resi += 1;
                    if (fgtu((arg0 as c_ulonglong), (arg1 as c_ulonglong)) != cres[resi as usize]) { abort(); }
                    resi += 1;
                    if (fleu((arg0 as c_ulonglong), (arg1 as c_ulonglong)) != cres[resi as usize]) { abort(); }
                    resi += 1;
        }
    }
    exit(0);
    return 0;
}
