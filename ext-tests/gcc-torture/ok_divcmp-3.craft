// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/divcmp-3.c
// tags: portable c89 needs-libc
// c-note: char/unsigned char arguments are promoted to i32 before the
// c-note: division, as in C.
extern "C" {
    fn abort() -> void;
}
fn test1(x: c_char) -> i32 {
    if ((x as i32) / 100 == 3) { return 1; }
    return 0;
}
fn test1u(x: c_uchar) -> i32 {
    if ((x as i32) / 100 == 3) { return 1; }
    return 0;
}
fn test2(x: c_char) -> i32 {
    if ((x as i32) / 100 != 3) { return 1; }
    return 0;
}
fn test2u(x: c_uchar) -> i32 {
    if ((x as i32) / 100 != 3) { return 1; }
    return 0;
}
fn test3(x: c_char) -> i32 {
    if ((x as i32) / 100 < 3) { return 1; }
    return 0;
}
fn test3u(x: c_uchar) -> i32 {
    if ((x as i32) / 100 < 3) { return 1; }
    return 0;
}
fn test4(x: c_char) -> i32 {
    if ((x as i32) / 100 <= 3) { return 1; }
    return 0;
}
fn test4u(x: c_uchar) -> i32 {
    if ((x as i32) / 100 <= 3) { return 1; }
    return 0;
}
fn test5(x: c_char) -> i32 {
    if ((x as i32) / 100 > 3) { return 1; }
    return 0;
}
fn test5u(x: c_uchar) -> i32 {
    if ((x as i32) / 100 > 3) { return 1; }
    return 0;
}
fn test6(x: c_char) -> i32 {
    if ((x as i32) / 100 >= 3) { return 1; }
    return 0;
}
fn test6u(x: c_uchar) -> i32 {
    if ((x as i32) / 100 >= 3) { return 1; }
    return 0;
}
fn main() -> i32 {
    for (var c: i32 = -128; c < 256; c += 1) {
        if (test1(c as c_char) != 0) { abort(); }
        if (test1u(c as c_uchar) != 0) { abort(); }
        if (test2(c as c_char) != 1) { abort(); }
        if (test2u(c as c_uchar) != 1) { abort(); }
        if (test3(c as c_char) != 1) { abort(); }
        if (test3u(c as c_uchar) != 1) { abort(); }
        if (test4(c as c_char) != 1) { abort(); }
        if (test4u(c as c_uchar) != 1) { abort(); }
        if (test5(c as c_char) != 0) { abort(); }
        if (test5u(c as c_uchar) != 0) { abort(); }
        if (test6(c as c_char) != 0) { abort(); }
        if (test6u(c as c_uchar) != 0) { abort(); }
    }
    return 0;
}
