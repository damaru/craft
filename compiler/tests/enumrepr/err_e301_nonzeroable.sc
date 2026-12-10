// expect: E301 line 5
// q: Q200
enum Bad: u8 { A = 1, B = 2 }
fn f() -> void {
    var b: Bad;
}
