// mode: run
// spec/lib/meta.md §5.9: `sizeof` of a type VALUE.  A `const U: type = i32`
// holds a type at compile time; `sizeof(U)` lays out the type it holds, the
// same hole as `sizeof(type_of(x))` seen without a meta query.
comptime fn s() -> usize { const U: type = i32; return sizeof(U); }

const N: usize = s();

fn main() -> i32 { return (N - 4) as i32; }
