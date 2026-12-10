// expect: E606 line 2
// xfail: `T: type` arguments to fn @ are elaborated as values (E511) and the type-name argument is then E308, so this program reports E300/E511/E308 instead of the E606 cycle; the abort it used to produce is fixed
// The array length of S calls f with S as its type argument; elaborating
// that argument demands S's own type while S is DS_TYPE_RESOLVING: a cycle
// between an item type and a compile-time call (spec/language.md §2.2).
fn @f(T: type) -> i32 { return 1; }
struct S { a: [f(S)]i32, }
