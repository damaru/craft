// exit: 4
// Regression for ISS-725: a local var referenced only in typeof(x) must not
// trigger a -Wunused-variable warning in generated C.

fn main() -> i32 {
    var x: i32 = 1;
    var y: i32 = sizeof(typeof(x)) as i32;
    return y;
}
