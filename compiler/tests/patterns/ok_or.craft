// q: Q50
enum E { A(i32), B(i32), C }

fn variant_sets(s: E) -> i32 {
    return match s {
        E.A(x) | E.B(x) => x,
        E.C => 0,
    };
}

fn literal_sets(n: i32) -> i32 {
    return match n {
        0 | 1 | 2 => 1,
        default => 0,
    };
}

fn nested_sets(t: (i32, i32)) -> i32 {
    return match t {
        (0, x) | (x, 1) => x,
        default => 0,
    };
}
