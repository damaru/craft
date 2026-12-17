// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/delay.c
// tags: portable c89
// c-note: dg -std=gnu89 dropped. K&R definition with implicit int
// c-note: normalized. The gotos to foo1/foo2 are rewritten as a
// c-note: structured test (a == 2 returns 3 via foo2; every other
// c-note: value falls through foo1 and returns 2). b is unused in C.

fn foo(a: i32, b: i32) -> i32 {
    if (a == 2) {
        return 3;
    }
    return 2;
}
