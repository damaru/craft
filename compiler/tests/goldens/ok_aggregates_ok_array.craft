// dump: hir
// q: Q164 Q44
fn fill() -> usize {
    const a: [4]i32 = [1, 2, ..];
    return a.len;
}

fn full() -> usize {
    const b: [3]i32 = [1, 2, 3];
    return b.len;
}

fn nested() -> usize {
    const c: [2][2]i32 = [[1, 2], [3, 4]];
    return c.len;
}

fn nested_fill() -> usize {
    const d: [2][3]u8 = [[1, ..], [..]];
    return d.len;
}
