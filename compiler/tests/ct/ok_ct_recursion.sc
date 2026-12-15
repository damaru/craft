comptime fn fac(n: i32) -> i32 {
    if (n <= 1) {
        return 1;
    }
    return n * fac(n - 1);
}
const F: i32 = fac(4);
