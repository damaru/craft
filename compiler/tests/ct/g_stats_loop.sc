// flags: --stats
// `--stats` must count the work the expansion did, not just the constants
// the driver re-evaluated.  A `const` whose initialiser is a `comptime fn` call is
// folded at build time, so ct_eval_const later spends one step on the
// folded node; before the second counter the same program printed
// `1 compile-time steps`.  The runner compares diagnostics only, so the
// step count itself is checked by tests/cli/run.sh; here `--stats` must at
// least leave the NDJSON stream and the exit status alone.
comptime fn sum(n: u32) -> u32 {
    var s: u32 = 0;
    var i: u32 = 0;
    while (i <= n) {
        s = s + i;
        i = i + 1;
    }
    return s;
}
const S: u32 = sum(999);
fn main() -> i32 { return 0; }
