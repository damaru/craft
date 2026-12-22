// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr53409.c
// tags: portable c89
// c-note: the zero-length array b[0] is widened to [2]i32 (indexing
// c-note: a [0] member is E300; b[0] and b[1] are written). The int
// c-note: cast on a in the inner loop step is dropped (a is i32).
// c-note: var-global accesses are inside unsafe.
var a: i32 = 0;
var b: [2]i32 = [0, 0];
var c: i32 = 0;
var d: i32 = 0;
var e: i32 = 0;
var f: i32 = 0;
fn main() -> i32 {
    var g: i32 = 0;
    unsafe {
        if (f != 0) {
            e = 0;
        }
        g = d;
        for (c = 0; c <= 1; c += 1) {
            for (a = 0; a <= 1; a += 1) {
                b[c as usize] = g;
            }
            a = 0;
        }
    }
    return 0;
}
