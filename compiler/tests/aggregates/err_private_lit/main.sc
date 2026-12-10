// expect: E204 line 7
// q: Q38
// xfail: qualified struct literal privacy path aborts in the typer (internal E399)
use d = include(dep.sc);

fn f() -> d.S {
    return d.S { secret: 1 };
}
