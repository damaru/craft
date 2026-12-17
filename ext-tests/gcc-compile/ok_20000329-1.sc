// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20000329-1.c
// tags: portable c89
// c-note: *buf++ steps are sequenced explicitly; buf is a var parameter.
// c-note: time_giop_encode falls off the end in C; a return 0.0 is added.
// c-note: inline on giop_encode_ulong is dropped.
var giop_tx_big_endian: i32 = 0;
fn giop_encode_ulong(i: c_ulong, var buf: ptr c_char) -> void {
    var be: i32 = 0;
    unsafe {
        be = giop_tx_big_endian;
    }
    if (be != 0) {
        unsafe {
            *(buf as ptr c_ulong) = i;
        }
    } else {
        unsafe {
            *buf = (i & (255 as c_ulong)) as c_char;
            buf = buf + 1;
            *buf = ((i >> 8) & (255 as c_ulong)) as c_char;
            buf = buf + 1;
            *buf = ((i >> 16) & (255 as c_ulong)) as c_char;
            buf = buf + 1;
            *buf = ((i >> 24) & (255 as c_ulong)) as c_char;
        }
    }
}
fn time_giop_encode(l: c_ulong) -> f64 {
    var buf: [4]c_char = [0, ..];
    for (var c: i32 = 0; c < 536870912; c += 1) {
        giop_encode_ulong(l, (&buf[0]) as ptr c_char);
    }
    return 0.0;
}
fn main(ac: i32, av: ptr ptr c_char) -> i32 {
    unsafe {
        giop_tx_big_endian = 1;
    }
    var t: f64 = time_giop_encode(0);
    return 0;
}
