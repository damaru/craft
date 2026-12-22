// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20001205-1.c
// tags: portable c89 gcc-ext
// c-note: the empty-string asm in rdfpcr is dropped (outputs zero-initialised);
// c-note: static inline becomes plain fn; swcr is copied to a mutable local.
fn rdfpcr() -> c_ulong {
    var tmp: c_ulong = 0;
    var ret: c_ulong = 0;
    return ret;
}
fn swcr_update_status(swcr: c_ulong, fpcr: c_ulong) -> c_ulong {
    var v: c_ulong = swcr;
    v = v & ~(0x7e0000 as c_ulong);
    v = v | ((fpcr >> (3 as c_ulong)) & (0x7e0000 as c_ulong));
    return v;
}
fn osf_getsysinfo(flags: c_ulong) -> c_ulong {
    var w: c_ulong = swcr_update_status(flags, rdfpcr());
    return w;
}