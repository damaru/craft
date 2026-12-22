// dump: hir
// q: Q85
// `for x in arr` is the loop statement over the array value, binding x by
// copy.
fn f(arr: [4]i32) -> i32 {
    var sum: i32 = 0;
    for x in arr {
        sum = sum + x;
    }
    return sum;
}
