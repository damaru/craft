// expect: E609 line 6 col 62
// sizeof of a type-valued const that holds an ABSTRACT parameter is E609, the
// same code `sizeof` of the parameter directly gives: the const has a
// compile-time `type` value, but the layout of that type cannot be decided at
// compile time, so it must not be turned into a value here.
comptime fn sz(T: type) -> usize { const U: type = T; return sizeof(U); }

fn f(T: type) -> usize { return sz(T); }

fn main() -> i32 { return 0; }
