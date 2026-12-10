// expect: E204 line 7 col 9
// q: Q38
use d = include(dep.sc);

fn read(x: d.S) -> i32 {
    return match x {
        d.S { secret } => secret,
    };
}
