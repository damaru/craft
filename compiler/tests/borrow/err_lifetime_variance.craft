// q: Q76
// expect: E010 line 9
// expect: E010 line 23
// §10.6: `mut(a, T)` is invariant in `T`, so `mut(b, ref(b, i32))` is not
// accepted as `mut(a, ref(a, i32))` even when `b: a`; and `dyn_own(R + a)` is
// covariant in `a`, so a cast bounded by `b` cannot flow to a result bounded
// by `a` without `b: a`.
fn mut_inv_bad(a: lifetime, b: lifetime + a)(m: mut(b, ref(b, i32))) -> mut(a, ref(a, i32)) {
    return m;
}

requirement Writer(T: type) {
    fn write(self: ref(T)) -> i32;
}

struct Buf { n: i32 }

fn Buf.write(self: ref(Buf)) -> i32 { return self.n; }

satisfy Writer(Buf) { const write = Buf.write; }

fn dyn_own_bad(a: lifetime, b: lifetime)(x: own(Buf)) -> dyn_own(Writer + a) {
    return x as dyn_own(Writer + b);
}

fn main() -> i32 { return 0; }
