// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr58564.c
// tags: portable c89 needs-libc
// c-note: the global pointer d starts null and is set in main
// c-note: inside unsafe (item-level borrowing of a var global is
// c-note: E401); the &c == d pointer comparison is also in
// c-note: unsafe. The (0, ...) comma expression is sequenced and
// c-note: the unsigned | 0U result converts back to i32.
extern "C" {
    fn abort() -> void;
}
var a: i32 = 0;
var b: i32 = 0;
var c: ptr c_short = null;
var d: ptr ptr c_short = null;
fn main() -> i32 {
    unsafe {
        d = (&c) as ptr ptr c_short;
        var eqv: i32 = if ((&c) as ptr ptr c_short == d) { 1 } else { 0 };
        var xv: i32 = a ^ 1;
        var lv: i32 = if ((1 != 0) && (xv != 0)) { 1 } else { 0 };
        var bw: i32 = eqv & lv;
        var cmpv: i32 = if (0 > bw) { 1 } else { 0 };
        b = cmpv | 0;
        if (b != 0) {
            abort();
        }
        return 0;
    }
}
