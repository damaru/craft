// q: Q202
// A mask method: `all` and `any` return `bool` by value.
fn all_set(m: mask(4)) -> bool {
    return m.all();
}

fn any_set(m: mask(4)) -> bool {
    return m.any();
}
