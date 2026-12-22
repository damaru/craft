// q: Q76
// §10.6: ref, mut (and slices) are covariant in their lifetime; a value with
// the longer lifetime `b` is accepted where the shorter `a` is expected when
// `b: lifetime + a` is stated. `dyn_own(R + a)` is covariant in `a` too.
fn cov_ref(a: lifetime, b: lifetime + a)(x: ref(b, i32)) -> ref(a, i32) {
    return x;
}

fn cov_mut_life(a: lifetime, b: lifetime + a)(m: mut(b, i32)) -> mut(a, i32) {
    return m;
}

requirement Writer(T: type) {
    fn write(self: ref(T)) -> i32;
}

struct Buf { n: i32 }

fn Buf.write(self: ref(Buf)) -> i32 { return self.n; }

satisfy Writer(Buf) { const write = Buf.write; }

fn cov_dyn_own(a: lifetime, b: lifetime + a)(x: own(Buf)) -> dyn_own(Writer + a) {
    return x as dyn_own(Writer + b);
}

fn main() -> i32 { return 0; }
