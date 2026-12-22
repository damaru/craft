// dump: hir
// q: Q108
fn pair() -> (i32, bool) { return (1, true); }

fn first() -> i32 {
    const t: (i32, bool) = pair();
    return t.0;
}

fn second() -> bool {
    const t = pair();
    return t.1;
}

fn len() -> usize {
    const t: ((i32, i32), u8) = ((1, 2), 3);
    return t.0.0 as usize + t.0.1 as usize;
}
