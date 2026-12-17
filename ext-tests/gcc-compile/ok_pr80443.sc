// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr80443.c
// tags: portable c89
// c-note: The signed 1-bit int bit-field a is rewritten as a plain
// c-note: i32 field. C 1-bit signed fields hold only 0 or -1, so each
// c-note: assignment is normalised: an odd value becomes -1, an even
// c-note: value becomes 0. Reads then see the C values directly.
// c-note: (d || c.a) is spelled on != 0 forms cast back to i32. All
// c-note: globals are accessed inside unsafe.
struct S {
    a: i32
}
var b: S = S {};
var c: S = S {};
var d: c_schar = 0;
var e: c_schar = 0;
var f: c_schar = 0;
fn foo() -> void {
    unsafe {
        while (f != (0 as c_schar)) {
            var g: c_schar = (b.a as c_schar);
            if (g != (0 as c_schar)) {
                var raw1: i32 = (~(1 + ((((d != (0 as c_schar)) || (c.a != 0))) as i32)));
                if ((raw1 & 1) != 0) {
                    b.a = -1;
                } else {
                    b.a = 0;
                }
            }
            if ((b.a < (g as i32)) && (b.a != 0)) {
                g = (0 as c_schar);
            }
            if (b.a > c.a) {
                var raw2: i32 = (g as i32);
                if ((raw2 & 1) != 0) {
                    b.a = -1;
                } else {
                    b.a = 0;
                }
            }
            var raw3: i32 = (e as i32);
            if ((raw3 & 1) != 0) {
                c.a = -1;
            } else {
                c.a = 0;
            }
        }
    }
}
