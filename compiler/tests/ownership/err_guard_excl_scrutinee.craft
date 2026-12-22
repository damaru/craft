// q: Q124
// Q124: a match guard may not form `^` on the scrutinee (E001).
// expect: E001 line 15
pragma(no_copy)
struct Inner {
    x: i32,
}

fn take_mut(m: mut(Inner)) -> bool {
    return m.x > 0;
}

fn f(var o: Inner) -> i32 {
    match o {
        Inner { x } if take_mut(^o) => { return x; }
        Inner { x } => { return 0 - x; }
    }
}

fn main() -> i32 {
    return f(Inner { x: 1 });
}
