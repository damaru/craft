// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/signed1bitfield-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the signed 1-bit field is rewritten as a plain i32 with an
// c-note: explicit mask and sign extension (low bit set becomes -1),
// c-note: which is all this test uses the field for; no layout or
// c-note: sizeof dependence. __builtin_abort becomes abort and the
// c-note: noinline attribute is dropped. Global reads/writes are in
// c-note: unsafe (E401).
extern "C" {
    fn abort() -> void;
}
struct Sf { b: i32 }
var f: Sf = Sf { b: 0 };
var gi: i32 = 55;
fn check(a: i32) -> void {
    if (a == 0) {
        abort();
    }
}
fn main() -> i32 {
    var iv: i32 = 0;
    var t: i32 = 0;
    var mb: i32 = 0;
    var tt: i32 = 0;
    unsafe {
        iv = gi;
    }
    if (iv != 5) {
        t = 1;
    }
    t = t * 5;
    mb = t & 1;
    if (mb != 0) {
        mb = 0 - 1;
    }
    unsafe {
        f.b = mb;
        tt = f.b;
    }
    check(tt);
    return 0;
}
