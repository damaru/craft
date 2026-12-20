// mode: run
// exit: 10
// q: Q53
// The accept side of E401: inside `unsafe`, a `var` global may be read,
// written and borrowed, and the uses after the block are the same operations.
var g: i32 = 0;
fn main() -> i32 {
    var v: i32 = 0;
    unsafe {
        g = 1;
        g += 2;
        var r: ref(i32) = &g;
        var m: mut(i32) = ^g;
        v = g + *r + *m;
    }
    v = v + 1;
    return v;
}
