// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/xdi.c
// tags: portable c89 needs-libc gcc-ext
// c-note: K&R definitions normalized; the 876243243874343LL literal
// c-note: is a typed c_longlong local (it exceeds i32). fee is an
// c-note: implicit declaration in C, declared extern "C". The
// c-note: *p++/*pp-- steps are sequenced explicitly; p and pp are
// c-note: var parameters.
extern "C" {
    fn fee(x: c_longlong) -> i32;
}
fn foo(p: ptr c_longlong, a: i32, b: i32) -> void {
    var v: c_longlong = 876243243874343;
    unsafe {
        *(p + ((a + b) as usize)) = v;
    }
}
fn bar(var p: ptr c_longlong, var pp: ptr c_longlong) -> i32 {
    var a: c_longlong = 0;
    var pv: c_longlong = 0;
    unsafe {
        *p = a;
        p = p + 1;
    }
    unsafe {
        pv = *p;
    }
    fee(pv);
    unsafe {
        var tv: c_longlong = *pp;
        *p = tv;
        p = p + 1;
        pp = pp - 1;
    }
    unsafe {
        var tv2: c_longlong = *pp;
        *p = tv2;
        p = p + 1;
        pp = pp - 1;
    }
    unsafe {
        return p as i32;
    }
}
