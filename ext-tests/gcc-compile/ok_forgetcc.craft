// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/forgetcc.c
// tags: portable c89
// c-note: dg -std=gnu89 dropped. K&R definition with implicit int
// c-note: return normalized. Indexing through ptr and the short
// c-note: conversions are inside unsafe / explicit as casts.

fn foo(hp: ptr c_short, p: ptr i32, a: i32) -> i32 {
    var gt: bool = false;
    unsafe {
        hp[10 as usize] = a as c_short;
        p[0 as usize] = 10;
        gt = hp[10 as usize] > (0 as c_short);
    }
    if (gt) {
        return 1;
    }
    return 0;
}
