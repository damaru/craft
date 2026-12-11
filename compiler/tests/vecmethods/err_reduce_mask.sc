// expect: E300 line 7 col 32
// expect: E300 line 8 col 40
// q: Q202
// `reduce_add` and `reduce_add_ordered` are vector methods; a mask receiver
// is E300 at each call.
fn f(m: mask(4)) -> i32 {
    const a: i32 = m.reduce_add();
    const b: i32 = m.reduce_add_ordered();
    return a + b;
}
