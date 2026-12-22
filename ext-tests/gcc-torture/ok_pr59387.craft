// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr59387.c
// tags: portable c89 needs-libc
// c-note: the global pointer e starts null and is set in main
// c-note: inside unsafe (item-level borrowing of a var global is
// c-note: E401). The struct global b, char global c and int
// c-note: global a are accessed in unsafe. c-- converts through
// c-note: i32 back to c_char.
extern "C" {
    fn abort() -> void;
}
struct S { f1: i32 }
var a: i32 = 0;
var d: ptr i32 = null;
var e: ptr ptr i32 = null;
var f: i32 = 0;
var c: c_char = 0;
var b: S = S { f1: 0 };
fn main() -> i32 {
    unsafe {
        e = (&d) as ptr ptr i32;
        a = -19;
        while (a != 0) {
            b.f1 = 0;
            while (b.f1 < 24) {
                c = ((c as i32) - 1) as c_char;
                b.f1 += 1;
            }
            *e = (&f) as ptr i32;
            if (d == null) {
                return 0;
            }
            a += 1;
        }
        return 0;
    }
}
