// q: Q76
// expect: E010 line 14
// expect: E010 line 16
// expect: E010 line 19
// §10.6: `ref(a, T)` is covariant in `a`, so `ref(static, T)` is accepted
// where `ref(a, T)` is expected, but not the reverse: using a non-static
// lifetime (including a single-lifetime body, where there is no second
// lifetime whose end marker could expose the flow) where `static` is
// required needs `a: static`, which no parameter bound can state.
struct Wrap(a: lifetime) { r: ref(a, i32) }

fn want(w: Wrap(static)) -> i32 { return *w.r; }

fn leak_ref(a: lifetime, x: ref(a, i32)) -> ref(static, i32) { return x; }

fn leak_wrap(a: lifetime, x: Wrap(a)) -> Wrap(static) { return x; }

fn leak_call(a: lifetime, x: ref(a, i32)) -> i32 {
    return want(Wrap(a) { r: x });
}

fn main() -> i32 { return 0; }
