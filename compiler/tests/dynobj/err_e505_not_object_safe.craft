// expect: E505 line 6
// q: Q135 Q154
// PartialEq is not object safe: its operation has two parameters of T, not
// only the receiver (generics.md §5, Requirement 24), so dyn_ref(a, PartialEq)
// is E505 at type formation.
fn bad(a: lifetime, d: dyn_ref(a, PartialEq)) -> i32 {
    return 0;
}
