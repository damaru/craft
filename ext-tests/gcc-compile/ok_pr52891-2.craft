// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr52891-2.c
// tags: portable c89 gcc-ext needs-cpp
// c-note: __SIZEOF_INT__ > 2 selects the 22-bit variant; the packed
// c-note: structs become pragma(align(1)) structs. The 22-bit
// c-note: bit-field s becomes a plain c_uint field (read-only use,
// c-note: no layout observed). The literal-1 ternary is folded to
// c-note: its selected arm.
pragma(align(1))
struct S {
    s: c_uint
}
pragma(align(1))
struct T {
    t: S
}
var c: T = T { t: S { s: 0 } };
var a: i32 = 0;
var b: i32 = 0;
var d: i32 = 0;
fn foo() -> void {
    var cv: bool = false;
    var av: i32 = 0;
    var bv: i32 = 0;
    unsafe {
        cv = (c.t.s == (0 as c_uint)) && (d < 0);
        av = a;
        bv = b;
    }
    if ((cv as i32) < av) {
        unsafe {
            b = 0;
        }
    }
}
