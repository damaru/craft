// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/hi.c
// tags: portable c89
// c-note: dg -std=gnu89 dropped. K&R definition with implicit int
// c-note: return normalized.

fn foo(a: c_short, b: c_short) -> i32 {
    return (a < b) as i32;
}
