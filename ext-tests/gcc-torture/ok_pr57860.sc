// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr57860.c
// tags: portable c99 needs-libc
// c-note: global pointers b/f/h start null and are set in main
// c-note: inside unsafe (item-level borrowing of a var global is
// c-note: E401). The chained *f = *h = rhs is sequenced, and
// c-note: 0x1FFFFFFFFLL is held in a c_longlong local (E313 as a
// c-note: cast suffix). var globals and pointer derefs are in
// c-note: unsafe; the C for(;;g++) is a while(true) with g += 1.
extern "C" {
    fn abort() -> void;
}
var a: i32 = 0;
var b: ptr i32 = null;
var c: i32 = 0;
var d: i32 = 0;
var e: i32 = 0;
var f: ptr i32 = null;
var g: i32 = 0;
var h: ptr i32 = null;
var karr: [1]i32 = [1];
fn foo(p: i32) -> i32 {
    unsafe {
        while (true) {
            while (c != 0) {
                c -= 1;
            }
            var mask: c_longlong = 8589934591;
            var bv: i32 = *b;
            var av: i32 = a;
            var cmpv: c_longlong = (mask ^ (av as c_longlong)) & (bv as c_longlong);
            var rhs: i32 = if (p > (cmpv as i32)) { 1 } else { 0 };
            *f = rhs;
            *h = rhs;
            if (karr[g as usize] != 0) {
                return 0;
            }
            g += 1;
        }
    }
}
fn main() -> i32 {
    unsafe {
        b = (&a) as ptr i32;
        f = (&e) as ptr i32;
        h = (&d) as ptr i32;
    }
    foo(1);
    unsafe {
        if (d != 1) {
            abort();
        }
        return 0;
    }
}
