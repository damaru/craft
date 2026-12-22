// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr35171.c
// tags: portable c89
// c-note: a and d are var parameters (assigned in the body) and c is a
// c-note: var parameter (c -= 4). The short arithmetic is done in i32 and
// c-note: cast back to c_short; the ternary b ? b : e becomes an if
// c-note: expression with e widened to i32.
fn f(var a: i32, b: i32, var c: c_short, var d: i32, e: c_short) -> i32 {
    for (var i: i32 = 1; i <= 2; i += 1) {
        c = ((c as i32) - 4) as c_short;
        a = c as i32;
        var t: i32 = if (b != 0) { b } else { e as i32 };
        d = d + t;
    }
    return a + d;
}
