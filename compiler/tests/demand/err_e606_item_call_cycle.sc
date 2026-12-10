// expect: E606 line 2
// xfail: safec aborts in hir_verify_core ("reachable expression kind 18 has no type") after the demand cycle instead of reporting E606
// The array length of S calls f with S as its type argument; elaborating
// that argument demands S's own type while S is DS_TYPE_RESOLVING: a cycle
// between an item type and a compile-time call (spec/language.md §2.2).
fn @f(T: type) -> i32 { return 1; }
struct S { a: [f(S)]i32, }
