// mode: run
// exit: 32
// ISS-145: a `comptime fn` used before its declaration.  Items are order-independent
// everywhere else, so the natural reading order must work too.
// q: Q152
fn main() -> i32 {
    const a: [3]i32 = mk_arr();
    const t: (i32, i32) = mk_tup();
    return a[2] + t.1;
}

comptime fn mk_arr() -> token { return quote { [10, 20, 30] }; }
comptime fn mk_tup() -> token { return quote { (1, 2) }; }
