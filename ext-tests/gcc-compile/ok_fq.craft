// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/fq.c
// tags: portable c89
// c-note: *i++ and *o++ are sequenced as read/write then pointer
// c-note: step, inside unsafe; the ptr parameters are var because
// c-note: the body steps them. (32 - 13) is folded to 19. The
// c-note: bias constant 0x20202020 is composed through a u64 local
// c-note: (a large literal is rejected in a c_uint context, E313).

fn expand_to_ascii(var i: ptr i32, var o: ptr i32) -> void {
    var x: c_uint = 0;
    var y: c_uint = 0;
    var out: c_uint = 0;
    var x1: c_uint = 0;
    var bias: u64 = 538976288;
    unsafe {
        x = *i as c_uint;
        i = i + 1;
    }
    y = x >> 19;
    out = y / 91;
    out = ((out << 8) | (y % 91));
    x = x << 13;
    y = x >> 19;
    out = ((out << 8) | (y / 91));
    out = ((out << 8) | (y % 91));
    unsafe {
        *o = (out + (bias as c_uint)) as i32;
        o = o + 1;
        x1 = *i as c_uint;
        i = i + 1;
    }
    x = ((x << 26) | (x1 >> 6));
}
