// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/divmod-1.c
// tags: portable c89 needs-libc
// c-note: the implicit-int K&R-style definitions get i32 return types.
// c-note: signed char/short operands are promoted to i32 before the
// c-note: division or modulo, as in C.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn div1(x: c_schar) -> i32 {
    return (x as i32) / (-1);
}
fn div2(x: c_short) -> i32 {
    return (x as i32) / (-1);
}
fn div3(x: c_schar, y: c_schar) -> i32 {
    return (x as i32) / (y as i32);
}
fn div4(x: c_short, y: c_short) -> i32 {
    return (x as i32) / (y as i32);
}
fn mod1(x: c_schar) -> i32 {
    return (x as i32) % (-1);
}
fn mod2(x: c_short) -> i32 {
    return (x as i32) % (-1);
}
fn mod3(x: c_schar, y: c_schar) -> i32 {
    return (x as i32) % (y as i32);
}
fn mod4(x: c_short, y: c_short) -> i32 {
    return (x as i32) % (y as i32);
}
fn mod5(x: c_long, y: c_long) -> c_long {
    return x % y;
}
fn mod6(x: c_ulong, y: c_ulong) -> c_ulong {
    return x % y;
}
fn main() -> i32 {
    if (div1((-128) as c_schar) != 128) { abort(); }
    if (div2((-32768) as c_short) != 32768) { abort(); }
    if (div3((-128) as c_schar, (-1) as c_schar) != 128) { abort(); }
    if (div4((-32768) as c_short, (-1) as c_short) != 32768) { abort(); }
    if (mod1((-128) as c_schar) != 0) { abort(); }
    if (mod2((-32768) as c_short) != 0) { abort(); }
    if (mod3((-128) as c_schar, (-1) as c_schar) != 0) { abort(); }
    if (mod4((-32768) as c_short, (-1) as c_short) != 0) { abort(); }
    if (mod5(1342177280 as c_long, (2 as c_long)) != (0 as c_long)) { abort(); }
    if (mod6(1342177280 as c_ulong, (2 as c_ulong)) != (0 as c_ulong)) { abort(); }
    exit(0);
    return 0;
}
