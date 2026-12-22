// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr78574.c
// tags: portable c89
// c-note: The label L and goto L are kept inside unsafe; the goto
// c-note: jumps back into the inner loop body exactly as in C
// c-note: (check mode). The discarded expression l ^ m | a is
// c-note: assigned to a dummy local with the C grouping (l ^ m) | a.
// c-note: b[j + 1] = 2 indexes past the one-element array b; it is
// c-note: spelled as a pointer index from &b[0] inside unsafe. The
// c-note: uninitialised j, k and i are zero-initialised. d ^= h
// c-note: widens h to i32. All globals are accessed inside unsafe.
var a: i32 = 0;
var d: i32 = 0;
var f: i32 = 0;
var g: i32 = 0;
var b: [1]i32 = [0];
var h: c_short = 0;
fn main() -> i32 {
    unsafe {
        var j: c_long = 0 as c_long;
        var k: i32 = 0;
        var i: i32 = 0;
        while (j != (0 as c_long)) {
            i = 0;
            while (i < 6) {
                var l: i32 = a;
                var m: i32 = (((d != 0) || (g != 0)) as i32);
                L: ;
                var dummy: i32 = (((l ^ m) | a));
                i = (i + 1);
            }
            var bp: ptr i32 = ((&b[0]) as ptr i32);
            bp[((j + (1 as c_long)) as usize)] = 2;
            k = (k + 1);
            while (g != 0) {
                d = ((d ^ (h as i32)));
                if (f != 0) {
                    while (true) {
                    }
                }
                g = (g + 1);
            }
            j = ((j + (1 as c_long)) as c_long);
        }
        if (k != 0) {
            goto L;
        }
        return 0;
    }
}
