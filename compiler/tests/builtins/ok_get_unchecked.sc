// q: Q59
fn f() -> i32 {
    var a: [4]i32 = [0, 1, 2, 3];
    const x: i32 = *get_unchecked(&a, 1);
    var b: [4]i32 = [0, 0, 0, 0];
    const m: mut(i32) = get_unchecked_mut(^b, 1);
    *m = 3;
    return x;
}
