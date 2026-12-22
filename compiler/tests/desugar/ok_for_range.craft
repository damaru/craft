// dump: hir
// q: Q85
// `for i in 0..n` is the loop statement over the range, with `continue` and
// `break` in the body.
fn f(n: i32) -> i32 {
    var sum: i32 = 0;
    for i in 0..n {
        if i == 3 {
            continue;
        }
        if i == 5 {
            break;
        }
        sum = sum + i;
    }
    return sum;
}
