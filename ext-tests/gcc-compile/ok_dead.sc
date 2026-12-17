// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/dead.c
// tags: portable c89
// c-note: dg -std=gnu89 dropped. K&R definition with implicit int
// c-note: parameter and return normalized to a typed i32 form.

fn foo(var a: i32) -> i32 {
    a += 1;
    return (a == 0) as i32;
}
