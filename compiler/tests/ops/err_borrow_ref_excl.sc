// q: Q122
// expect: E003 line 4
fn f(r: ref(_, i32)) -> i32 {
    const s = ^r;
    return *s;
}
