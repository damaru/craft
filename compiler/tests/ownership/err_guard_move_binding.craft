// q: Q124
// Q124: a by-value match guard sees its binding only as a shared borrow; it
// may not move the binding (E002).
// expect: E002 line 16
pragma(no_copy)
struct Inner {
    x: i32,
}

fn eat(v: Inner) -> bool {
    return v.x > 0;
}

fn f(o: Option(Inner)) -> i32 {
    match o {
        Option.Some(v) if eat(v) => { return 1; }
        Option.Some(v) => { return v.x; }
        Option.None => { return 0; }
    }
}

fn main() -> i32 {
    return f(Option.Some(Inner { x: 1 }));
}
