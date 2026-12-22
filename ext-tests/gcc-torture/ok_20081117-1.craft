// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20081117-1.c
// tags: portable c99 needs-libc gcc-ext
// c-note: Bit-fields a:16/b:32/c:16 become plain c_ulonglong fields (no layout
// c-note: is asserted; b's value fits in 32 bits). Struct tag s renamed s_t and
// c-note: global s renamed sg (single namespace). The large constant is held in
// c-note: a u64 const and cast. noinline and the int32plus dg directive dropped.
struct s_t { a: c_ulonglong, b: c_ulonglong, c: c_ulonglong }
var sg: s_t = s_t { a: 1 as c_ulonglong, b: 0 as c_ulonglong, c: 2 as c_ulonglong };
extern "C" {
    fn abort() -> void;
}
fn f(sp: s_t, i: c_uint) -> i32 {
    if (sp.b == (i as c_ulonglong)) {
        return 1;
    }
    return 0;
}
fn main() -> i32 {
    const bv: u64 = 0x87654321;
    unsafe {
        sg.b = bv as c_ulonglong;
        if (f(sg, bv as c_uint) == 0) {
            abort();
        }
    }
    return 0;
}
