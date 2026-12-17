// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/flo.c
// tags: portable c89
// c-note: dg -std=gnu89 dropped. K&R definition with implicit int
// c-note: return normalized. The unused local b (initialised to 0.0
// c-note: and never read) is dropped.

fn foo(a: f64) -> i32 {
    return (a == 0.0) as i32;
}
