// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20101013-1.c
// tags: portable c99 needs-libc gcc-ext
// c-note: noinline/noclone dropped. void* maps to ptr void; (void*)0 is null.
// c-note: long long maps to c_longlong. *i write is in unsafe via a local copy.
extern "C" {
    fn abort() -> void;
}
fn get_addr_base_and_unit_offset(base: ptr void, i: ptr c_longlong) -> ptr void {
    var ip: ptr c_longlong = i;
    unsafe {
        *ip = 0 as c_longlong;
    }
    return base;
}
fn build_int_cst(base: ptr void, offset: c_longlong) -> ptr void {
    if (offset != 4 as c_longlong) {
        abort();
    }
    return base;
}
fn build_ref_for_offset(base: ptr void, offset: c_longlong) -> ptr void {
    var base_offset: c_longlong = 0 as c_longlong;
    var b2: ptr void = get_addr_base_and_unit_offset(base, (&base_offset) as ptr c_longlong);
    return build_int_cst(b2, base_offset + offset / (8 as c_longlong));
}
fn main() -> i32 {
    var ret: ptr void = build_ref_for_offset(null, 32 as c_longlong);
    if (ret != null) {
        abort();
    }
    return 0;
}
