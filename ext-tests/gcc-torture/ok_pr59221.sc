// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr59221.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the ternary f ? f : 1 << g is an if expression with
// c-note: an explicit conversion to c_short in the else arm.
// c-note: __builtin_abort is abort. var global accesses are in
// c-note: unsafe.
extern "C" {
    fn abort() -> void;
}
var a: i32 = 1;
var b: i32 = 0;
var d: i32 = 0;
var e: c_short = 0;
fn main() -> i32 {
    unsafe {
        while (b != 0) {
            b += 1;
        }
        var fv: c_short = a as c_short;
        var gg: i32 = 15;
        e = if ((fv as i32) != 0) { fv } else { ((1 << gg) as c_short) };
        var hv: i32 = e as i32;
        d = if (hv == 83647) { 0 } else { hv };
        if (d != 1) {
            abort();
        }
        return 0;
    }
}
