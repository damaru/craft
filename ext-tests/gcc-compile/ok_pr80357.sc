// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr80357.c
// tags: portable c99
// c-note: typedef char a becomes a type alias. The volatile cast in
// c-note: f is dropped and the dereference is a discarded expression
// c-note: inside unsafe. The continue is sequenced with a skip flag
// c-note: so the b += 2 step still runs. 8 / 2 is folded to 4. The
// c-note: shifts widen through i32 and narrow back to c_char. &c plus
// c-note: the offset is formed inside unsafe from the global c. The
// c-note: uninitialised h and i are zero-initialised.
type a = c_char;
var b: a = 0 as a;
var c: a = 0 as a;
var d: i32 = 0;
var e: i32 = 0;
fn f(g: ptr void) -> void {
    unsafe {
        (*(g as ptr i32));
    }
}
fn j() -> void {
    unsafe {
        var h: a = 0 as a;
        var i: a = 0 as a;
        while (b != (0 as a)) {
            d = (b as i32);
            i = (((i as i32) >> (b as i32)) as a);
            var skip: bool = false;
            if (i != (0 as a)) {
                skip = true;
            }
            if (!skip) {
                var p: ptr a = ((&c) as ptr a);
                p = (p + (((b as i32) >> 2)));
                f((p as ptr void));
                h = (0 as a);
                while (h < (4 as a)) {
                    if (((i as i32) << (h as i32)) != 0) {
                        e = 0;
                    }
                    h = ((h + (1 as a)) as a);
                }
            }
            b = (((b as i32) + 2) as a);
        }
    }
}
