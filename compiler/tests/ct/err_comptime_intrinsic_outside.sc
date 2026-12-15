// expect: E116 line 5
// A body-less comptime fn is an intrinsic declaration, legal only in a
// compiler-provided unit (ISS-217).
struct TypeKind { x: i32 }
comptime fn kind_of(T: type) -> TypeKind;

fn main() -> i32 { return 0; }
