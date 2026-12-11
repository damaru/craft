// source: refs/c-testsuite/tests/single-exec/00136.c
// tags: portable c89 needs-cpp
// review: ok
// c-note: FOO is defined, so the first branch is kept and the #error branch
// is dropped; after #undef FOO the #ifndef FOO branch (c, d) is the one
// taken; the second #ifdef FOO takes its #else (e_, f_); the unconditional
// int e_; int f_; after it re-declare e_ and f_, which C merges as
// tentative definitions, so each is declared once here
var a: i32 = 0;
var b: i32 = 0;
var c: i32 = 0;
var d: i32 = 0;
var e: i32 = 0;
var f: i32 = 0;
var e_: i32 = 0;
var f_: i32 = 0;
fn main() -> i32 {
    return 0;
}