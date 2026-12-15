// expect: E505 line 10
// q: Q185
// `for x in v` desugars to the `Iterator`/`IntoIter` query; a type that
// satisfies neither is E505.
struct P { x: i32 }

fn main() -> i32 {
    var p: P = P { x: 1 };
    var n: i32 = 0;
    for x in p {
        n = n + 1;
    }
    return n;
}
