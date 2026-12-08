// expect: E499 line 2
union U(T: type) where Eq(T) { a: T, b: i32 }
