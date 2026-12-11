// expect: E300 line 5 col 12
// q: Q202
// `store` takes the slice, the index and the value: three arguments.
fn f(a: vec(f32, 4)) -> void {
    a.store();
}
