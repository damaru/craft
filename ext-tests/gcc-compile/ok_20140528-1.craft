// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20140528-1.c
// tags: portable c89
// c-note: the large c_uint masks (1 << 25) - 1 and 0x1000000 are
// c-note: built with shifts in c_uint (the literals exceed the c_uint
// c-note: literal range), and ~gfp_notmask is 0 - gfp_notmask - 1.
fn f(flags: c_uint, capabilities: c_uint) -> c_uint {
    var gfp_mask: c_uint = 0;
    var gfp_notmask: c_uint = 0;
    var mask: c_uint = ((1 as c_uint) << (25 as c_uint)) - (1 as c_uint);
    gfp_mask = flags & mask;
    if ((capabilities & (1 as c_uint)) == (0 as c_uint)) {
        gfp_mask = gfp_mask | ((1 as c_uint) << (24 as c_uint));
    }
    var nmask: c_uint = (0 as c_uint) - gfp_notmask - (1 as c_uint);
    return gfp_mask & nmask;
}
