// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20021205-1.c
// tags: portable c89 needs-libc
// c-note: the forward struct typedef is dropped (struct x is defined
// c-note: before use); baz(0) passes a typed null local; the function
// c-note: pointer field read (*foo())->bar is spelled (*(*xp)).bar.
struct x {
    bar: (i32) -> ptr c_char,
}
extern "C" {
    fn baz(s: ptr c_char) -> ptr void;
}
fn foo() -> ptr ptr x {
    var z: ptr c_char = null;
    var bp: ptr void = baz(z);
    var r: ptr ptr x = null;
    unsafe {
        r = bp as ptr ptr x;
    }
    return r;
}
fn xyzzy() -> i32 {
    var xp: ptr ptr x = foo();
    var xf: (i32) -> ptr c_char = null;
    unsafe {
        xf = (*(*xp)).bar;
    }
    var res: ptr c_char = xf(0);
    var bv: ptr void = baz(res);
    return 3;
}
