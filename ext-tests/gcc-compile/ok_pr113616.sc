// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr113616.c
// tags: portable c89
// c-note: K&R declaration struct A foo() becomes a named extern "C"
// c-note: declaration returning A_s (the call result is unused). GNU
// c-note: void* arithmetic and pointer subtraction go through usize/i64
// c-note: casts inside unsafe. Locals g/h renamed gv/hv.
struct A_s { a: ptr A_s }
struct B_s { b: c_long }
struct C_s { c: B_s, d: A_s }
var e: ptr C_s = null;
extern "C" {
    fn foo(x: c_long) -> A_s;
}
fn bar() -> void {
    var f: i32 = 0;
    var gv: ptr C_s = null;
    var hv: ptr A_s = null;
    unsafe {
        gv = null;
        var ev: ptr C_s = e;
        if (ev != null) {
            var addr: usize = ((&(*gv).d) as ptr A_s) as usize;
            var chv: i64 = (addr as c_char) as i64;
            var base: i64 = ev as usize as i64;
            gv = ((base - chv) as usize) as ptr C_s;
        }
        hv = null;
        if (gv != null) {
            hv = (*(&(*gv).d)).a;
        }
    }
    while (gv != null) {
        var bv: c_long = 0;
        unsafe {
            f = (gv as usize) as i32;
            var bp: ptr B_s = gv as ptr B_s;
            bv = (*bp).b;
        }
        foo(bv);
        unsafe {
            gv = null;
            if (hv != null) {
                var addr2: usize = ((&(*gv).d) as ptr A_s) as usize;
                var chv2: i64 = (addr2 as c_char) as i64;
                var base2: i64 = hv as usize as i64;
                gv = ((base2 - chv2) as usize) as ptr C_s;
            }
            if (hv != null) {
                hv = (*hv).a;
            }
        }
    }
}
