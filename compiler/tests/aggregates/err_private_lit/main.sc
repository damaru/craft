// expect: E204 line 6
// q: Q38
use d = include(dep.sc);

fn f() -> d.S {
    return d.S { secret: 1 };
}
