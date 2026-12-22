// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/931102-2.c
// tags: portable c89
// c-note: K&R definition normalised; own is renamed ownp (own is
// c-note: reserved). own->vcr is read once into ov and reused for
// c-note: both indices; all accesses are inside unsafe. The
// c-note: implicit-int return gains a return 0.
struct VCR {
    a: i32
}
struct VCRC {
    vcr: [8]VCR
}
struct OWN {
    vcr: c_char
}
var Own: [16]OWN = [OWN { vcr: 0 as c_char }, ..];
fn f(x: ptr VCRC, ownp: ptr OWN) -> i32 {
    unsafe {
        var ov: i32 = ((*ownp).vcr as i32);
        var i1: usize = (ov / 8) as usize;
        var i2: usize = (ov % 8) as usize;
        x[i1].vcr[i2].a -= 1;
        x[i1].vcr[i2].a = x[i1].vcr[i2].a;
    }
    return 0;
}
