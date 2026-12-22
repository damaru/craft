// expect: E302 line 6 col 5
// q: Q121
// Tuple scrutinee: (E, E).  E302 names the missing "(E.B, E.B)".
enum E { A, B }
fn f(t: (E, E)) -> i32 {
    match t {
        (E.A, _) => { return 1; }
        (E.B, E.A) => { return 2; }
    };
    return 0;
}
