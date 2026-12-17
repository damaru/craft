// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr43784.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the anonymous structs inside union u are named SD and SE
// c-note: and struct s is Ss; p and q cannot be item-level pointers to
// c-note: fields of the var global v, so they are var globals set from
// c-note: v inside main in unsafe; __builtin_abort becomes abort.
struct Ss { a: [256]c_uchar }
struct SD { b: Ss, c: i32 }
struct SE { c: i32, b: Ss }
union U { d: SD, e: SE }
var v: U = U { d: SD { b: Ss { a: [0, ..] }, c: 0 } };
var p: ptr Ss = null;
var q: ptr Ss = null;
extern "C" {
    fn abort() -> void;
}
fn rp() -> Ss {
    unsafe {
        return *p;
    }
}
fn qp() -> void {
    unsafe {
        *q = rp();
    }
}
fn main() -> i32 {
    var i: i32 = 0;
    unsafe {
        p = (&v.d.b) as ptr Ss;
        q = (&v.e.b) as ptr Ss;
    }
    for (var ii: i32 = 0; ii < 256; ii += 1) {
        i = ii;
        unsafe {
            (*p).a[i] = i as c_uchar;
        }
    }
    qp();
    for (var jj: i32 = 0; jj < 256; jj += 1) {
        i = jj;
        unsafe {
            if ((*q).a[i] != (i as c_uchar)) {
                abort();
            }
        }
    }
    return 0;
}
