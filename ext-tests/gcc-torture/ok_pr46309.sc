// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr46309.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the asm volatile memory clobber in main is dropped; the
// c-note: ternary abort test is rewritten as an if with staged
// c-note: bools (pure terms, same value); q is a var global pointer
// c-note: set and read inside unsafe.
var q: ptr c_uint = null;
extern "C" {
    fn abort() -> void;
}
fn bar(p: ptr c_uint) -> void {
    var pp: ptr c_uint = p;
    unsafe {
        var pv: c_uint = *pp;
        if (pv != 2 as c_uint && pv != 3 as c_uint) {
            var qv: c_uint = *q;
            var a1: bool = ((qv & 263 as c_uint) == (0 as c_uint));
            var a2: bool = a1 || pv != (1 as c_uint);
            if (!a2) {
                abort();
            }
        }
    }
}
fn main() -> i32 {
    var x: c_uint = 0;
    var y: c_uint = 0;
    x = 2;
    bar((&x) as ptr c_uint);
    x = 3;
    bar((&x) as ptr c_uint);
    y = 1;
    x = 0;
    unsafe {
        q = (&y) as ptr c_uint;
    }
    bar((&x) as ptr c_uint);
    y = 0;
    x = 1;
    bar((&x) as ptr c_uint);
    return 0;
}
