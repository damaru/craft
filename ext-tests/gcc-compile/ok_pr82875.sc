// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr82875.c
// tags: portable c89
// c-note: the ternary statement d ? (a %= c) * (e *= ...) : 0 is sequenced
// c-note: through locals with integer promotions spelled out (a %= c is
// c-note: done in c_long, then cast back to c_schar; the e *= factor uses
// c-note: the unsigned value of (a ? f : b)). goto lab is kept in unsafe.
var a: c_schar = 0;
var b: c_uint = 0;
var c: c_long = 0;
var d: c_long = 0;
var e: c_longlong = 0;
fn foo() -> void {
    unsafe {
        a = 6 as c_schar;
        var f: c_short = a as c_short;
        while ((0 as i32) != 0) {
            while (a <= (7 as c_schar)) {
                while (true) {
                }
                lab: while (c <= (73 as c_long)) {
                }
                e = 20 as c_longlong;
                if (d != (0 as c_long)) {
                    a = ((a as c_long) % c) as c_schar;
                    var uval: c_uint = b;
                    if (a != (0 as c_schar)) {
                        uval = f as c_uint;
                    }
                    e = e * (uval as c_longlong);
                }
            }
        }
        goto lab;
    }
}
