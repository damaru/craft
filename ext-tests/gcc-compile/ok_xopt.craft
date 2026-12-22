// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/xopt.c
// tags: portable c89
// c-note: K&R unsigned parameters normalized to c_uint; the
// c-note: implicit-int return type converts each unsigned result
// c-note: with as i32. Large masks (0x010fffff, 0xfffff001,
// c-note: 0xff00000a, 0x100000ff) are composed from small literals
// c-note: because literals above the c_uint range fail E313.
fn proc1(a: c_uint) -> i32 {
    var m: c_uint = ((1 as c_uint) << 24) | ((15 as c_uint) << 16) | 65535;
    return ((a >> 20) & m) as i32;
}

fn proc2(a: c_uint) -> i32 {
    var m: c_uint = (0 as c_uint) - (4095 as c_uint);
    return ((a << 17) & m) as i32;
}

fn proc3(a: c_uint) -> i32 {
    var m: c_uint = ((255 as c_uint) << 24) | 10;
    return ((a & m) >> 25) as i32;
}

fn proc4(a: c_uint) -> i32 {
    var m: c_uint = ((16 as c_uint) << 24) | 255;
    return ((a & m) << 25) as i32;
}

fn proc5(a: c_uint) -> i32 {
    return ((a >> 24) as c_uchar) as i32;
}

fn proc6(a: c_uint) -> i32 {
    return ((a as c_uchar) as i32) << 30;
}
