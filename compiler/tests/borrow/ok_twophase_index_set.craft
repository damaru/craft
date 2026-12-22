// mode: run
// q: Q80 Q81 Q122
// The compiler-formed exclusive borrow of the base for `a[i] = e` is
// two-phase; the right-hand side `a.len` is evaluated before the store (Q81),
// so `a[i] = a.len` is accepted.
fn f() -> void {
    var a: [4]usize = [1, 2, 3, 4];
    var i: usize = 1;
    a[i] = a.len;
}

fn main() -> i32 {
    return 0;
}
