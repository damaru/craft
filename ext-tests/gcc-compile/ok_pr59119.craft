// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr59119.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __SIZE_TYPE__ is spelled usize. memmove and memset are
// c-note: taken from cinclude string.h (the C extern declarations
// c-note: are dropped). buf is a var parameter because the body
// c-note: steps it. Field reads, the null-pointer cast and the
// c-note: pointer steps are inside unsafe.
use sm = cinclude("string.h");
struct NumberFieldWidths {
    n_prefix: c_long,
    n_spadding: c_long
}
fn fill_number(var buf: ptr c_char, spec: ptr const NumberFieldWidths) -> void {
    var np: c_long = 0;
    unsafe {
        np = (*spec).n_prefix;
    }
    if (np != (0 as c_long)) {
        var dp: ptr void = null;
        var sp: ptr const void = null;
        unsafe {
            dp = buf as ptr void;
            buf = buf + (np as usize);
        }
        sm.memmove(dp, sp, (np as usize) * sizeof(c_char));
    }
    var ns: c_long = 0;
    unsafe {
        ns = (*spec).n_spadding;
    }
    if (ns != (0 as c_long)) {
        var dp2: ptr void = null;
        unsafe {
            dp2 = buf as ptr void;
            buf = buf + (ns as usize);
        }
        sm.memset(dp2, 0, ns as usize);
    }
}
