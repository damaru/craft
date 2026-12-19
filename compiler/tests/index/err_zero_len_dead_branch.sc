// expect: E300 line 9
// q: Q35
// ISS-722: indexing a zero-length array [0]T is statically rejected with E300
// uniformly regardless of branch reachability.
struct Z { a: i32, d: [0]i32 }
fn main() -> i32 {
    var z: Z = Z { a: 0, d: [] };
    if false {
        return z.d[0];
    }
    return 0;
}
