// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/920501-11.c
// tags: portable c89 gcc-ext
// c-note: dg -std=gnu89 line dropped. The compound literals become
// c-note: local struct variables; their addresses are cast to i32
// c-note: inside unsafe (address-first cast). Falling off the end
// c-note: becomes return i.
struct s1 {
    s: i32
}
fn foo() -> i32 {
    var inner: s1 = s1 { s: 1 };
    var outer: s1 = s1 { s: 0 };
    var v: i32 = 0;
    unsafe {
        v = ((&inner) as ptr void) as i32;
    }
    outer.s = v;
    var i: i32 = 0;
    unsafe {
        i = ((&outer) as ptr void) as i32;
    }
    return i;
}
