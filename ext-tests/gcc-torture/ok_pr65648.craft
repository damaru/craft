// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr65648.c
// tags: portable c89 needs-libc gcc-ext
// c-note: globals are renamed ga/gb_ptr/gc_/gd/ge/gf/gi_ptr/gj;
// c-note: the file-scope pointer i = &f is built in main; whole
// c-note: main is in unsafe; the empty asm volatile barriers in
// c-note: foo/bar are dropped (foo becomes empty); the boolean
// c-note: subterms of (!a) - (c <= e) are sequenced to locals;
// c-note: the "" string is a one-char array; __builtin_abort
// c-note: becomes abort.
extern "C" {
    fn abort() -> void;
}
var ga: i32 = 0;
var gb_ptr: ptr i32 = null;
var gc_: i32 = 0;
var gd: i32 = 0;
var ge: c_short = 1 as c_short;
var gf: c_longlong = 0 as c_longlong;
var gi_ptr: ptr c_longlong = null;
var gj: c_uchar = 0;
fn foo_fn(x: i32, y: ptr i32) -> void {
    return;
}
fn bar_fn(x: ptr const c_char, y: c_longlong) -> void {
    if ((y != (0 as c_longlong))) {
        abort();
    }
}
fn main() -> i32 {
    unsafe {
        var k: i32 = 0;
        gb_ptr = (&k) as ptr i32;
        var b1: i32 = ((ga == 0) as i32);
        var b2: i32 = ((gc_ <= (ge as i32)) as i32);
        gj = ((b1 - b2) as c_uchar);
        gi_ptr = (&gf) as ptr c_longlong;
        var ip: ptr c_longlong = gi_ptr;
        *ip = gj as c_longlong;
        var av: i32 = ga;
        var fv: c_longlong = gf;
        foo_fn(av, (&k) as ptr i32);
        var empty: [1]c_char = [0 as c_char];
        bar_fn((&empty[0]) as ptr const c_char, fv);
    }
    return 0;
}
