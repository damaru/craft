// q: Q102
// expect: E404 line 9
// expect: E200 line 10
// expect: E114 line 3
// flags: --no-rebuild
// dep.sci is not a valid interface document.  Reading it reports E114;
// with --no-rebuild the reader refuses to rebuild dep.sc over it (E404),
// and the unresolved export then fails (E200).
include("dep.sc");
fn f() -> i32 { return A; }
