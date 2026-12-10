// expect: E327 line 4
// q: Q200
var seed: u8 = 7;
enum Bad: u8 { A = seed, B }
