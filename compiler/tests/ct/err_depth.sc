// expect: E600 line 2
comptime fn down(n: u32) -> u32 { return down(n + 1); }
const N: u32 = down(0);
