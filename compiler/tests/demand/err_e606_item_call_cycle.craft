// expect: E606 line 6
// The array length of S calls f with S as its type argument; elaborating
// that argument demands S's own type while S is DS_TYPE_RESOLVING: a cycle
// between an item type and a compile-time call (spec/language.md §2.2).
comptime fn f(T: type) -> i32 { return 1; }
struct S { a: [f(S)]i32, }
