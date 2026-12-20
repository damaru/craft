// mode: run
// q: Q76
// §10.6 / Q76: a declared outlives bound `b: lifetime + a` is an assumption
// inside the body, and well-formedness of `ref(a, S(a, b))` gives the
// implied bounds of the struct type (`b: a` here).
struct Pair(a: lifetime, b: lifetime + a) {
    x: ref(a, i32),
    y: ref(b, i32),
}

fn pick(a: lifetime, b: lifetime + a)(x: ref(a, i32), y: ref(b, i32)) -> ref(a, i32) {
    return y;
}

fn via_struct(a: lifetime, b: lifetime)(p: ref(a, Pair(a, b))) -> ref(a, i32) {
    return p.y;
}

fn main() -> i32 { return 0; }
