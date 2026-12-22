// expect: E300 line 6
// q: Q66
// Two different c_* types are never equal, even when they have the same C
// representation on the target (LP64: c_long and c_longlong are both 64 bits).
fn f(x: c_long) -> c_longlong {
    return x;
}
