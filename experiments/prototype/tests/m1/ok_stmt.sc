// statements: decls, return, while, if/else, unsafe, assignments, expr statements
fn stmts(n: i32, p: mut(i32)) -> i32 {
    const k: i32 = 0;
    var total: i32 = 0;
    var m = 1;
    while total < n {
        total += 1;
        total -= 0;
        total = total + m;
    }
    if total == 0 {
        return 0;
    } else if total == 1 {
        return 1;
    } else {
        k;
    }
    unsafe {
        helper(total);
    }
    if total > 2 { m = 2; }
    *p = 3;
    return total;
}
