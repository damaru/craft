// q: Q100
fn f() -> i32 {
    struct S { x: i32 }
    union U { a: i32, b: u32 }
    enum E { A, B }
    var s: S = S { x: 42 };
    var u: U = U { a: 7 };
    var e: E = E.A;
    match e {
        E.A => {},
        E.B => {},
    }
    var uv: i32 = 0;
    unsafe { uv = u.a; }
    return s.x + uv;
}
