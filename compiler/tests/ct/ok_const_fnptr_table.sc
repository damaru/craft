// mode: run
// exit: 1
// q: Q119
// ISS-718: a file-scope const table of named function pointers is valid.
fn f() -> i32 { return 1; }
fn g() -> i32 { return 2; }
const TBL: [2](() -> i32) = [f, g];

fn main() -> i32 {
    return TBL[0]();
}
