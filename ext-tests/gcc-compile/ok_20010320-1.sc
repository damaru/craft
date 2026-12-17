// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20010320-1.c
// tags: portable c89 gcc-ext
// c-note: the 1-bit fields become plain c_uint fields; the implicitly
// c-note: declared f becomes an extern "C" decl; 0xffffffff is built in a
// c_ulonglong local (literal range limits in cast contexts); the local start is renamed start_v (reserved word).
struct sec {
    name: ptr const c_char,
    id: i32,
    index: i32,
    next: ptr sec,
    flags: c_uint,
    user_set_vma: c_uint,
    reloc_done: c_uint,
    linker_mark: c_uint,
    gc_mark: c_uint,
    segment_mark: c_uint,
    vma: c_ulonglong,
}
extern "C" {
    fn f(a: c_ulong, b: c_ulong) -> void;
}
fn pe_print_pdata(section: ptr sec) -> void {
    var i: c_ulonglong = 0;
    var start_v: c_ulonglong = 0;
    var stop: c_ulonglong = 0;
    var onaline: i32 = 24;
    var mask: c_ulonglong = 4294967295;
    for (i = start_v; i < stop; i += onaline as c_ulonglong) {
        var vma: c_ulonglong = 0;
        unsafe {
            vma = (*section).vma;
        }
        if (i + (24 as c_ulonglong) > stop) {
            break;
        }
        var shifted: c_ulonglong = (i + vma) >> (32 as c_ulonglong);
        var hi: c_ulong = (shifted & mask) as c_ulong;
        var lo: c_ulong = ((i + vma) & mask) as c_ulong;
        f(hi, lo);
    }
}