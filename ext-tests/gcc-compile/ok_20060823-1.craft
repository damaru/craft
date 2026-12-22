// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20060823-1.c
// tags: portable c89
// c-note: the function-local static int i becomes the file-scope
// c-note: var i_stat; the fn named test is renamed test_fn (test
// c-note: is reserved).
struct A { f: i32 }
var i_stat: i32 = 0;
extern "C" {
    fn foo(p: ptr i32) -> void;
}
fn test_fn(r: ptr A) -> ptr A {
    var f: ptr i32 = null;
    unsafe {
        f = (&(*r).f) as ptr i32;
        var same: bool = (f as ptr void) == (r as ptr void);
        var iv: i32 = i_stat;
        if ((iv == 0) && (!same)) {
            var ip: ptr i32 = (&i_stat) as ptr i32;
            foo(ip);
        }
    }
    return r;
}
