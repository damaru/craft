// dump: sir
// q: Q24
// while with continue and break, range for, and C-style for with an
// initialiser in its own scope.
fn loops(limit: i32) -> i32 {
    var sum: i32 = 0;
    var i: i32 = 0;
    while i < limit {
        i += 1;
        if i == 2 { continue; }
        if i == 5 { break; }
        sum += i;
    }
    for j in 0..limit {
        sum += j;
    }
    for (var k: i32 = 0; k < 3; k += 1) {
        sum -= k;
    }
    return sum;
}
