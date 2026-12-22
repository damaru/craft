// q: Q124
fn shared(t: (i32, i32)) -> i32 {
    return match &t {
        (a, b) => *a + *b,
    };
}

fn exclusive(t: (i32, i32)) -> i32 {
    var u = t;
    return match ^u {
        (a, b) => {
            *a = 1;
            *a + *b
        }
    };
}

fn destructure(t: (i32, i32)) -> i32 {
    const (a, b) = &t;
    return *a + *b;
}

fn nested(t: (i32, (i32, i32))) -> i32 {
    return match &t {
        (a, (b, c)) => *a + *b + *c,
    };
}
