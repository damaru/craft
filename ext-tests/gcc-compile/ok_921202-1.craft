// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/921202-1.c
// tags: portable c89
// c-note: dg-require-stack-size is dropped (harness option). The
// c-note: empty for loops over an already-declared i are sequenced
// c-note: as an assignment plus a counting while. The || chain is
// c-note: sequenced to preserve short-circuit order (h is called
// c-note: only when x == y); the take local is renamed
// c-note: take_flag (the plain name shadows a prelude declaration).
// c-note: g, h, j and k are extern C
// c-note: declarations matching their call shapes; f (implicit
// c-note: int) never returns in C, spelled here as while (true)
// c-note: with no fall-off return needed.
extern "C" {
    fn g(p: ptr c_long, s: c_long) -> i32;
    fn h(p: ptr c_long, q: ptr c_long, s: c_long) -> i32;
    fn j(x: i32) -> i32;
    fn k(p: ptr c_long) -> i32;
}
fn f() -> i32 {
    var dx: [2055]c_long = [0, ..];
    var dy: [2055]c_long = [0, ..];
    var s1: [2055]c_long = [0, ..];
    var x: i32 = 0;
    var y: i32 = 0;
    var i: i32 = 0;
    var s: c_long = 0;
    while (true) {
        s = 2055;
        g((&s1[0 as usize]) as ptr c_long, s);
        i = 0;
        while (i < 1) {
            i += 1;
        }
        dy[s as usize] = 74565;
        i = 0;
        while (i < 1) {
            i += 1;
        }
        var take_flag: bool = false;
        if (x != y) {
            take_flag = true;
        } else {
            var hv: i32 = h((&dx[0 as usize]) as ptr c_long, (&dy[0 as usize]) as ptr c_long, s);
            if (hv != 0) {
                take_flag = true;
            } else if (dx[s as usize] != (74565 as c_long)) {
                take_flag = true;
            }
        }
        if (take_flag) {
            j(y);
            k((&dy[0 as usize]) as ptr c_long);
        }
    }
}
