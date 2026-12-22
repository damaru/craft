// expect: E401 line 13 col 5
// expect: E401 line 14 col 5
// expect: E401 line 15 col 24
// expect: E401 line 16 col 24
// expect: E401 line 17 col 12
// q: Q53
// §6.4: reading, writing or borrowing (`&G`, `^G`) a top-level `var` global is
// an `unsafe` operation (§12.3), and an unsafe operation outside an `unsafe`
// block is E401 (§12.4).  Each of the three forms is rejected once, at the
// path that names the global.
var g: i32 = 0;
fn main() -> i32 {
    g = 1;
    g += 2;
    var r: ref(i32) = &g;
    var m: mut(i32) = ^g;
    return g + *r + *m;
}
