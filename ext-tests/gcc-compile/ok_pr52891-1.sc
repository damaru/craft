// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr52891-1.c
// tags: portable c89
// c-note: the nested struct T is hoisted to file scope. The 10-bit
// c-note: bit-field c becomes a plain c_uint field; the read masks
// c-note: to 10 bits. s is a var global read inside unsafe. The
// c-note: empty while (1) body is while (true) with an empty block.
struct T {
    c: c_uint
}
struct S {
    a: i32,
    b: T
}
var s: S = S { a: 0, b: T { c: 0 } };
fn bar(x: c_short, y: c_short, p: ptr ptr i32) -> void {
    unsafe {
        if ((((x != (0 as c_short)) && (y != (0 as c_short))) as i32) + **p != 0) {
            while (true) {
            }
        }
    }
}
fn foo(p: ptr ptr i32) -> void {
    var av: i32 = 0;
    var bv: c_short = 0;
    unsafe {
        av = s.a;
        bv = ((s.b.c & (1023 as c_uint)) as c_short);
    }
    bar(av as c_short, bv, p);
}
