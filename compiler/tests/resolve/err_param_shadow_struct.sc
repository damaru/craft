// expect: E201 line 5
// Regression for ISS-723: a parameter matching an enclosing struct name
// must report E201 rather than failing later with E308 ("not a type").
struct buffer { x: i32 }
fn f(buffer: i32) -> i32 {
    var p: ptr buffer = null;
    return buffer;
}
