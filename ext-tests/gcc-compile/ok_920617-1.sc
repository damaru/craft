// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/920617-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: implicit-int return normalised to void. sqrt is declared by
// c-note: cinclude math.h (the C file relies on an implicit declaration).
// c-note: xp is uninitialised in C and null here. *xp++ is sequenced:
// c-note: the sqrt result is stored, then xp is stepped, in unsafe.
use m = cinclude("math.h");
fn f() -> void {
    var xp: ptr f64 = null;
    var y: f64 = 0.0;
    var tmp: f64 = m.sqrt(y);
    unsafe {
        *xp = tmp;
        xp = xp + 1;
    }
}
