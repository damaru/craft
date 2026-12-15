comptime fn sum(n: u32) -> u32 {
    var s: u32 = 0;
    while (s < n) {
        s = s + 1;
    }
    return s;
}
const N: u32 = sum(3);
