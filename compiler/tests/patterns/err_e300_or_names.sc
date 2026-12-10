// expect: E300 line 7 col 18
// q: Q50
enum E { A(i32), B(i32), C }

fn f(s: E) -> i32 {
    return match s {
        E.A(x) | E.B(_) => x,
        E.C => 0,
    };
}
