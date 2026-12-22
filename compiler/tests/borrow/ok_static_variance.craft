// mode: run
// q: Q76
// §10.6: a `static` borrow is accepted where a shorter lifetime is expected,
// for `ref` and for a single-lifetime aggregate whose parameter is covariant.
struct Wrap(a: lifetime) { r: ref(a, i32) }

fn widen(a: lifetime, x: ref(static, i32)) -> ref(a, i32) { return x; }

fn widen_wrap(a: lifetime, x: Wrap(static)) -> Wrap(a) { return x; }

fn main() -> i32 { return 0; }
