// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/alias-access-path-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: struct tags a/b/c and variables a/a2/val collide in the single
// c-note: SafeC namespace (E201), so they are renamed a_s/b_s/c_s,
// c-note: aval/a2v/valg; cptr is built in main inside unsafe from (&valg)
// c-note: as ptr void cast to ptr c_s; __builtin_abort becomes abort; the
// c-note: missing return in C main becomes return 0.
struct a_s { val: i32 }
struct b_s { a: a_s }
struct c_s { b: b_s }
var aval: a_s = a_s { val: 1 };
var a2v: a_s = a_s { val: 0 };
var valg: i32 = 0;
extern "C" {
    fn abort() diverges;
}
fn main() -> i32 {
    var cptr: ptr c_s = null;
    var av: i32 = 0;
    var ava: i32 = 0;
    unsafe {
        var vp: ptr void = (&valg) as ptr void;
        cptr = vp as ptr c_s;
        (*cptr).b.a = aval;
    }
    unsafe {
        valg = 2;
        a2v = (*cptr).b.a;
        av = a2v.val;
        ava = aval.val;
    }
    if (av == ava) {
        abort();
    }
    return 0;
}
