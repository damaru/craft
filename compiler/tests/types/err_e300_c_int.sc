// expect: E300 line 5
// q: Q66
// c_int is a primitive type of its own, not an alias of i32.
fn f(x: c_int) -> i32 {
    return x;
}
