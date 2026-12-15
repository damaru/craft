// expect: E505 line 9
// expect: E505 line 9
// q: Q136
// A generic union's field rules apply at each instantiation: `[8]u8` is fine,
// but `T` instantiated with `str` (a borrow) breaks them, E505 naming `a`.
// The compiler prints the diagnostic twice, so both are expected.
union U(T: type) where Copy(T) { a: T, bits: [8]u8 }

struct W { u: U(str) }

fn main() -> i32 {
    return 0;
}
