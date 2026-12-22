// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr90275.c
// tags: portable c89 gcc-ext
// c-note: the dg -fpermissive option is dropped: implicit int
// c-note: globals a/b/c and fn e are given explicit types. The
// c-note: expression (a > e) compares a function value in C; it
// c-note: is approximated with the address of e as an integer.
// c-note: The GNU ?: statement runs its right side only when
// c-note: the comparison is false; that side-effect is kept.
var a: i32 = 0;
var b: i32 = 0;
var c: i32 = 0;
var d: c_longlong = 0 as c_longlong;
fn e() -> i32 {
    var f: c_char = 0 as c_char;
    var eaddr: c_ulonglong = 0 as c_ulonglong;
    unsafe {
        eaddr = ((&e) as ptr void) as c_ulonglong;
    }
    while (true) {
        unsafe {
            var t: i32 = 0;
            if ((c != 0)) {
                t = 5;
            } else {
                t = 0;
            }
            a = t;
            c = t;
            if (f != (0 as c_char)) {
                b = a;
                f = d as c_char;
            }
            var lhs: i32 = 0;
            if ((d != (0 as c_longlong)) || (b != 0)) {
                lhs = 1;
            }
            var rhs: i32 = 0;
            if ((a as c_ulonglong) > eaddr) {
                rhs = 1;
            }
            if (!(lhs < rhs)) {
                var alt: i32 = 0;
                if (b != 0) {
                    alt = 0;
                } else {
                    alt = f as i32;
                }
                if (alt == 0) {
                    d = d - (f as c_longlong);
                }
            }
        }
    }
    return 0;
}
