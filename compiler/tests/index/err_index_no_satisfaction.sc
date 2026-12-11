// q: Q106
// Plain has neither IndexSet nor IndexMut, so the element write is E505.
// expect: E505 line 7 col 6
struct Plain { x: i32 }
fn f() -> void {
    var p = Plain { x: 0 };
    p[0] = 5;
}
