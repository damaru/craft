// expect: E505 line 8
// M4b B23: `for` over a value whose type satisfies neither `Iterator` nor
// `IntoIter` is E505.
struct Plain { n: i32 }

fn walk(p: Plain) -> i32 {
    var s: i32 = 0;
    for v in p { s = s + 1; }
    return s;
}

fn main() -> i32 { return 0; }
