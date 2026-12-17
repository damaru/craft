// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/zero-strct-5.c
// tags: portable c89
// c-note: static inline is dropped (an inlining hint only, with no
// c-note: SafeC spelling needed for the empty body).
struct f { }

struct g1 {
    l: f
}

fn g(a: f, i: i32) -> void { }

fn h() -> void {
    var t: g1 = g1 { l: f { } };
    g(t.l, 1);
}
