// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr59417.c
// tags: portable c89
// c-note: the whole body is inside one unsafe block: the gotos
// c-note: (including the cross-branch jumps to lbl1 and lbl2)
// c-note: stay as gotos there, the globals are accessed there,
// c-note: and the labels become block-leading labels inside the
// c-note: for bodies (SafeC for bodies are blocks). The
// c-note: uninitialised e and t are zero-initialised (null / 0).
var a: i32 = 0;
var b: i32 = 0;
var d: i32 = 0;
var c: c_short = 0;
fn f() -> void {
    unsafe {
        if (b != 0) {
            var e: ptr i32 = null;
            if (d != 0) {
                for (; b != 0; a += 1) { lbl1: d = 0; }
                for (; d <= 1; d += 1) {
                    var q: ptr ptr i32 = (&e) as ptr ptr i32;
                    for (**q = 0; **q <= 0; **q += 1) { d = 0; }
                }
            }
        } else {
            var t: i32 = 0;
            for (c = 0; c < 77; c = (c + (1 as c_short))) { for (c = 0; c < 46; c = (c + (1 as c_short))) { } }
            for (; t <= 0; t += 1) { lbl2: ; }
            goto lbl1;
        }
        goto lbl2;
    }
}
