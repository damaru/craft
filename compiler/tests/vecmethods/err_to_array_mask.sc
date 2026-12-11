// expect: E300 line 5 col 22
// q: Q202
// `to_array` is a vector method; a mask receiver is E300 at the call.
fn f(m: mask(4)) -> [4]i32 {
    return m.to_array();
}
