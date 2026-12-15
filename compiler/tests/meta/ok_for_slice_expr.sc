// mode: run
// exit: 6
// ISS-661 (companion): a range-index slice `xs[0..3]` in compile-time code
// was E601 ("expression kind 17 is not supported") and the `for` over it
// could not walk a slice at all.  Now the sliceop evaluates to a CV_SLICE
// over the base's elements and the loop walks it: 1 + 2 + 3 = 6.
comptime fn sum() -> i32 {
    const xs: [3]i32 = [1, 2, 3];
    var n: i32 = 0;
    for x in xs[0..3] { n = n + x; }
    return n;
}

const N: i32 = sum();

fn main() -> i32 { return N; }
