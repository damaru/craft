// dump: hir
fn g(a: i32) -> i32 {
    var x: i32 = 0;
    if a == 1 {
        x = 1;
    } else if a == 2 {
        x = 2;
    } else {
        x = 3;
    }
    return x;
}
