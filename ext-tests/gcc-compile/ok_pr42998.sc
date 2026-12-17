// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr42998.c
// tags: portable c89 gcc-ext
// c-note: foo and bar are declaration-only extern "C" fns.
// c-note: __builtin_memset(opt + 2, 0, pad) becomes a bounded loop
// c-note: writing zero bytes. __builtin_constant_p(data_len) on a
// c-note: parameter is false, so the bar branch is taken directly.
extern "C" {
    fn foo(p: ptr void) -> void;
    fn bar(p: ptr void) -> void;
}
fn ndisc_fill_addr_option(var opt: ptr c_uchar, data_len: i32, addr_type: c_ushort) -> void {
    var pad: i32 = 0;
    if (addr_type == (32 as c_ushort)) {
        pad = 2;
    }
    var k: i32 = 0;
    while (k < pad) {
        unsafe {
            opt[((2 + k) as usize)] = 0 as c_uchar;
        }
        k += 1;
    }
    var pv: ptr void = null;
    unsafe {
        var p2: ptr c_uchar = opt + (2 as usize);
        pv = p2 as ptr void;
    }
    bar(pv);
}
