// q: Q106
// Blob has neither IndexSet nor IndexMut, so the element write is E505.
// expect: E505 line 7 col 6
struct Blob { x: i32 }
fn f() -> void {
    var p = Blob { x: 0 };
    p[0] = 5;
}
