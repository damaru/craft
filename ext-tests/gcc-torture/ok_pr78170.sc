// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr78170.c
// tags: portable c89 needs-libc
// c-note: the 15/17/2/30-bit bit-fields are plain i32 fields
// c-note: (values 0, 1 and -1 fit the declared widths); field
// c-note: independence is shown directly by the plain fields.
extern "C" {
    fn abort() -> void;
}
struct S0 { f0: i32, f1: i32, f2: i32, f3: i32, f4: i32, f5: i32, f6: i32, f7: i32, f8: i32 }
var a: i32 = 0;
var b: i32 = 0;
var d: i32 = 0;
var c: S0 = S0 { f0: 0, f1: 0, f2: 0, f3: 0, f4: 0, f5: 0, f6: 0, f7: 0, f8: 0 };
fn fn1() -> void {
    unsafe {
        d = 1;
        b = 1;
        while (b != 0) {
            var e: S0 = S0 { f0: 0, f1: 0, f2: 0, f3: 0, f4: 0, f5: 0, f6: 1, f7: 0, f8: 1 };
            c = e;
            c.f6 = 0 - 1;
            b = a;
        }
    }
}
fn main() -> i32 {
    unsafe {
        fn1();
        if (c.f7 != 0) {
            abort();
        }
        return 0;
    }
}
