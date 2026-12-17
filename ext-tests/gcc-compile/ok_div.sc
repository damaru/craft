// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/div.c
// tags: portable c89
// c-note: dg -std=gnu89 dropped. K&R definition with implicit int
// c-note: parameter and return normalized to typed i32 form.

fn foo(a: i32, b: i32) -> i32 {
    return a / b;
}
