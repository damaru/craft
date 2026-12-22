// q: Q202
// `reduce_add` and `reduce_add_ordered` fold the lanes to one lane value.
fn reduce(a: vec(f32, 8), b: vec(i32, 4)) -> f32 {
    const i: i32 = b.reduce_add();
    return a.reduce_add() + a.reduce_add_ordered();
}
