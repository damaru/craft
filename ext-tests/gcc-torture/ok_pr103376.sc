// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr103376.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the empty asm volatile barriers have no SafeC
// c-note: equivalent and are dropped; the noipa attribute is
// c-note: dropped. The large a constant is built from a u64
// c-note: local const in main (the literal exceeds the i32/c_long
// c-note: literal range); globals are var globals in unsafe.
var a_g: c_longlong = 0 as c_longlong;
var f_g: c_longlong = 0 as c_longlong;
var b_g: i32 = 0;
var c_g: i32 = 0;
var d_ptr: ptr i32 = null;
extern "C" {
    fn abort() -> void;
}
fn foo_fn(x: i32) -> void {
}
fn main() -> i32 {
    const av_u: u64 = 0x123456789abcdef0;
    unsafe {
        a_g = av_u as c_longlong;
    }
    var e: c_longlong = 0 as c_longlong;
    unsafe {
        e = a_g;
    }
    var bv: i32 = 0;
    unsafe {
        bv = b_g;
    }
    if (bv != 0) {
        var cv: i32 = 0;
        unsafe {
            cv = c_g;
            d_ptr = null;
        }
        foo_fn(cv);
        while (true) {
            var dv: i32 = 0;
            unsafe {
                dv = *d_ptr;
            }
            if (dv == 0) {
                break;
            }
        }
    }
    unsafe {
        f_g = a_g ^ e;
    }
    var fv: c_longlong = 0 as c_longlong;
    unsafe {
        fv = f_g;
    }
    if (fv != (0 as c_longlong)) {
        abort();
    }
    return 0;
}
