// expect: E200 line 10 col 12
// One unresolved name in a `comptime fn` body is one diagnostic.  The body build
// reports E200 and leaves an HX_ERR node; the value path that later evaluates
// the body must not diagnose the same syntax again (`E601: expression kind 0
// is not supported in compile-time code yet`, the second error this fixture
// used to expect).  A genuinely distinct second error still reports.
use m = include("../../std/meta.sc");

comptime fn f(a: i32) -> token {
    return nope;
}

fn main() -> i32 {
    f(1);
    return 0;
}
