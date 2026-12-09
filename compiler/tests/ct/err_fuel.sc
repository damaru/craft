// flags: --fuel 5
// expect: E600 line 5
fn @spin(n: u32) -> u32 {
    var s: u32 = 0;
    while (s < n) {
        s = s + 1;
    }
    return s;
}
const N: u32 = spin(100);
