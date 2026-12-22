// expect: E311 line 10 col 19
// expect: E311 line 11 col 14
// expect: E311 line 12 col 12
// expect: E311 line 13 col 16
// expect: E311 line 14 col 9
// ISS-198 neighbour: an item type has no inference context at all (tc->infer is
// NULL while item types are elaborated).  The hole used to become an untracked
// variable: a struct-field hole was accepted silently and a global hole
// aborted hir_verify_core on the initializer's non-ground type.
struct S { f: ptr _, }
type A = ptr _;
var G: ptr _;
enum E { A(ptr _) }
enum U: _ { B }
fn main() -> i32 { return 0; }
