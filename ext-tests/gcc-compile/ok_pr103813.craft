// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr103813.c
// tags: portable c89
// c-note: 0x21000000 and 0x20000000 are written decimal. The huge
// c-note: struct global and the two reads are kept as in C.
struct A {
    b: c_char,
    c: [553648128]c_char
}
var d: A = A { b: 0, c: [0, ..] };
fn foo() -> i32 {
    var v1: c_char = 0;
    var v2: c_char = 0;
    unsafe {
        v1 = d.c[536870912];
        v2 = d.c[1];
    }
    var t: bool = (v1 != (0 as c_char)) || (v2 != (0 as c_char));
    return t as i32;
}
