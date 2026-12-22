// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr89655.c
// tags: portable c89 gcc-ext
// c-note: the GNU omitted middle operand in (a > 3 ?: a) is
// c-note: expanded (value 1 when a > 3, else a) and re-evaluated
// c-note: each iteration; the ternary index is sequenced through
// c-note: a local. Global and pointer accesses are in unsafe.
var a: i32 = 0;
var b: i32 = 0;
var d: i32 = 0;
var c: ptr c_char = null;
fn foo() -> void {
    unsafe {
        var f: i32 = a;
        while (true) {
            f = 0;
            while (true) {
                var lim: i32 = 0;
                if (a > 3) {
                    lim = 1;
                } else {
                    lim = a;
                }
                if (!(f < lim)) {
                    break;
                }
                if (c[f] != (0 as c_char)) {
                    var base: i32 = 2;
                    if (f + 2 > a - 1) {
                        base = a - 1;
                    } else {
                        base = 2;
                    }
                    b = c[base * d] as i32;
                } else {
                    b = 0;
                }
                f += 1;
            }
        }
    }
}
