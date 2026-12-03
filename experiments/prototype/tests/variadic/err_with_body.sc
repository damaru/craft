// expect: allowed only in a foreign declaration
unsafe fn f(n: i32, ...) -> i32 {
    return n;
}
