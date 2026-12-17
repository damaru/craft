// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/icmp.c
// tags: portable c89
// c-note: dg -std=gnu89 dropped. K&R definition with implicit int
// c-note: normalized (the redundant (int) casts are dropped); b is
// c-note: var because the body increments/decrements it.

fn foo(a: i32, var b: i32) -> i32 {
    b += 1;
    if (a <= b) {
        if (a < b) {
            b -= 1;
        } else {
            b += 1;
        }
    }
    return b;
}
