// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20000326-1.c
// tags: portable c89
// c-note: switch becomes match on the c_ulong view of cmd so the large
// c-note: hex case constants fit (E313 in i32/c_uint contexts).
fn sys_reboot(magic1: i32, magic2: i32, cmd: i32, arg: ptr void) -> c_long {
    var v: c_ulong = cmd as c_ulong;
    match (v) {
        0x89ABCDEF => { return 1 as c_long; }
        0 => { return 2 as c_long; }
        0xCDEF0123 => { return 3 as c_long; }
        0x4321FEDC => { return 4 as c_long; }
        0xA1B2C3D4 => { return 5 as c_long; }
        default => { return 0 as c_long; }
    }
}
