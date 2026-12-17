// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr77766.c
// tags: portable c89 needs-libc
// c-note: goto L is rewritten: the target code (if (j) break;)
// c-note: stays as a plain break in the g loop, and the goto in
// c-note: the unreachable e loop (e is 0) becomes a break of
// c-note: the h loop, after which the e-loop update exits.
extern "C" {
    fn abort() -> void;
}
var a: c_char = 0;
var b: c_short = 0;
var d: c_short = 5;
var h: c_short = 0;
var c: [1]c_char = [0, ..];
var e: i32 = 0;
var f: i32 = 4;
var g: i32 = 0;
var j: i32 = 0;
fn main() -> i32 {
    unsafe {
        while (f != 0) {
            g = 0;
            while (g <= 32) {
                var i1: i32 = 0;
                while (i1 < 3) {
                    while (1 > (d as i32)) {
                        if (c[(b as usize)] != 0) {
                            break;
                        }
                    }
                    i1 += 1;
                }
                if (j != 0) {
                    break;
                }
                g += 1;
            }
            f = a as i32;
        }
        e = 0;
        while (e != 0) {
            d = (((d as i32) + 1) as c_short);
            while (h != 0) {
                break;
            }
            e = 0;
        }
        return 0;
    }
}
