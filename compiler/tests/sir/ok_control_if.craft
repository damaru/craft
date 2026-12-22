// dump: sir
// q: Q24 Q140
// if/else-if/else, expression if, short-circuit && and ||, and the literal
// true/false conditions whose untaken edge is omitted.
fn choose(a: i32, b: i32) -> i32 {
    var r: i32 = 0;
    if a > b {
        r = a;
    } else if a == b {
        r = 0;
    } else {
        r = b;
    }
    const v: i32 = if r > 10 { 1 } else { 2 };
    if a > 0 && b > 0 {
        r += v;
    }
    if a == 0 || b == 0 {
        r += 3;
    }
    if true {
        r += 1;
    }
    if false {
        r -= 1;
    }
    return r;
}
