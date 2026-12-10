// q: Q86
fn f() -> i32 {
    const p: own(i32) = box(7);
    return unbox(p);
}
