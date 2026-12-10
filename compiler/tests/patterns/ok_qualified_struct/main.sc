use d = include(dep.sc);

fn pattern(v: d.S) -> i32 {
    return match v {
        d.S { x, y } => x + y,
    };
}

fn whole() -> d.S {
    return d.S { x: 3, y: 4 };
}

fn destructure(v: d.S) -> i32 {
    const d.S { x, y } = v;
    return x + y;
}
