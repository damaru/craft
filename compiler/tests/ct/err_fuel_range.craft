// flags: --fuel 100
// expect: E600 line 8
// A range loop charges fuel per iteration: a 10^7-iteration loop at compile
// time must be stopped by the budget, not run to completion.
comptime fn spin(n: i64) -> i64 {
    var s: i64 = 0;
    for i in 0..n {
        s = s + 1;
    }
    return s;
}
const N: i64 = spin(10000000);
