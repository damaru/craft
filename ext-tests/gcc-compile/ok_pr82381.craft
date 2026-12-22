// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr82381.c
// tags: portable c89
// c-note: C integer promotions are spelled out: each operand is widened
// c-note: to i32, the arithmetic is done there, and the result is cast
// c-note: back to the c_short destination. Global accesses are in unsafe.
var b: c_schar = 0;
var h: c_schar = 0;
var c: c_ushort = 0;
var e: c_ushort = 0;
var d: c_short = 0;
var f: c_short = 0;
var g: c_short = 0;
fn foo() -> void {
    unsafe {
        if (h != (0 as c_schar)) {
            var a: c_short = (-((d as i32) + (c as i32) - (b as i32))) as c_short;
            f = ((e as i32) - (a as i32) + (d as i32)) as c_short;
        }
        if (c != (0 as c_ushort)) {
            g = 0 as c_short;
        }
    }
}
