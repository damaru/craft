// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20000802-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_memcpy is rewritten as libc memcpy (incidental
// c-note: builtin). The pointer difference is spelled with usize casts
// c-note: (pointer subtraction is E300, TI-10), and the ternary selecting
// c-note: &bs.b / &bs.c is sequenced.
struct foo {
    a: [3]c_char,
    b: c_char,
    c: c_char
}
var bs: foo = foo { a: [0, ..], b: 0, c: 0 };
var x: i32 = 0;
var y: [3]c_char = [0, ..];
extern "C" {
    fn memcpy(d: ptr void, s: ptr const void, n: usize) -> ptr void;
}
fn bar() -> void {
    var dst: ptr void = null;
    var src: ptr const void = null;
    var xv: i32 = 0;
    var diff: usize = 0;
    var base: ptr c_char = null;
    var sel: ptr c_char = null;
    unsafe {
        dst = (&bs.a[0]) as ptr void;
        src = (&y[0]) as ptr void as ptr const void;
    }
    var mr: ptr void = memcpy(dst, src, 3 as usize);
    unsafe {
        xv = x;
        if (xv != 0) {
            sel = (&bs.b) as ptr c_char;
        } else {
            sel = (&bs.c) as ptr c_char;
        }
        base = (&bs) as ptr c_char;
        diff = (sel as usize) - (base as usize);
        bs.a[1] = ((diff as i32) - 2) as c_char;
    }
}
