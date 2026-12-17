// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/zero-struct-1.c
// tags: portable c89 needs-libc
// c-note: the (struct g*) casts become explicit ptr g variables in
// c-note: h; post-increments f++/ff++ used as values are sequenced
// c-note: after each dereference. f/ff are var globals initialised in
// c-note: main inside unsafe; the zero-size dereferences themselves
// c-note: move no bytes, only the pointer increments are observable.
struct g { }
var y: [3]c_char = [0, ..];
var f: ptr c_char = null;
var ff: ptr c_char = null;
extern "C" {
    fn abort() -> void;
}
fn h() -> void {
    var t: g = g {};
    unsafe {
        var pf: ptr g = f as ptr g;
        var pff: ptr g = ff as ptr g;
        *pf = *pff;
        f = f + 1;
        ff = ff + 1;
        pf = f as ptr g;
        *pf = g {};
        f = f + 1;
        pff = ff as ptr g;
        t = *pff;
        ff = ff + 1;
    }
}
fn main() -> i32 {
    unsafe {
        f = (&y[0]) as ptr c_char;
        ff = (&y[0]) as ptr c_char;
    }
    h();
    unsafe {
        if (f != ((&y[2]) as ptr c_char)) {
            abort();
        }
        if (ff != ((&y[2]) as ptr c_char)) {
            abort();
        }
    }
    return 0;
}
