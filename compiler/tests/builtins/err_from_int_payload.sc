// expect: E200 line 5 col 22
// q: Q127
enum P { A(i32), B }
fn f(n: i32) -> Option(P) {
    return P.from_int(n);
}
