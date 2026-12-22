// mode: run
// q: Q76
// §10.6: a result type holding a borrow inside an aggregate follows the same
// elision rule, so `Option(ref(i32))` takes the lifetime of its single borrow
// parameter; a named lifetime ties each variant payload to the same region.
fn wrap(a: lifetime, x: ref(a, i32)) -> Option(ref(a, i32)) {
    return Option.Some(x);
}

fn wrap_elided(x: ref(i32)) -> Option(ref(i32)) {
    return Option.Some(x);
}

fn unwrap(a: lifetime, x: Option(ref(a, i32))) -> ref(a, i32) {
    return match x {
        Option.Some(r) => r,
        Option.None => unreachable()
    };
}

fn main() -> i32 { return 0; }
