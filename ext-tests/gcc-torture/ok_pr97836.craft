// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr97836.c
// tags: portable c89 needs-libc gcc-ext
// c-note: a && b(*e) is sequenced as an explicit 0/1 value (the branch
// c-note: is not taken since a is 0); global a accesses and the *e read
// c-note: are inside unsafe.
var a_g: i32 = 0;
extern "C" {
    fn abort() -> void;
}
fn b_fn(c: i32) -> i32 {
    return 0;
}
fn d_fn(e: ptr i32) -> ptr i32 {
    var av: i32 = 0;
    unsafe {
        av = a_g;
    }
    if (av != 0) {
        var ev: i32 = 0;
        unsafe {
            ev = *e;
        }
        var bv: i32 = b_fn(ev);
        var nv: i32 = 0;
        if (av != 0 && bv != 0) {
            nv = 1;
        }
        unsafe {
            a_g = nv;
        }
    }
    return e;
}
fn main() -> i32 {
    var f: i32 = 0;
    var rp: ptr i32 = d_fn((&f) as ptr i32);
    unsafe {
        if (rp != ((&f) as ptr i32)) {
            abort();
        }
    }
    return 0;
}
