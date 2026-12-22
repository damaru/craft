// q: Q124 Q36
// SI-066: a type that satisfies Drop may not be destructured by value.
// expect: E002 line 22
// expect: E002 line 22
pragma(no_copy)
struct Inner {
    x: i32,
}

struct D {
    p: Inner,
}

fn d_drop(self: mut(D)) {
}

satisfy Drop(D) {
    const drop = d_drop;
}

fn f(d: D) -> i32 {
    const D { p } = d;
    return p.x;
}

fn main() -> i32 {
    return f(D { p: Inner { x: 1 } });
}
