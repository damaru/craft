struct S {
    a: i32,
    b: [4]u8,
    c: []u8,
    d: ^[]u8,
    e: &i32,
    f: ^i32,
    g: own(S),
    h: own ptr i32,
    i: ref(a, i32),
    j: ref(_, i32),
    k: mut(static, i32),
    l: slice(a, u8),
    m: ptr const c_char,
    n: ptr(const(c_char)),
    o: (i32, bool),
    p: (i32, u8, bool,),
    q: (i32) -> bool,
    r: (i32, u8) -> (bool) -> i32,
    s: () -> void,
    t: i32 or bool,
    u: Vec(u8),
    v: Map(K, V),
    w: dyn_ref(a, Shape),
    x: dyn_own(R + Send),
    y: dyn_own(R + a + static),
    z: Buf(3),
    aa: Buf(N * 2),
    ab: m.T,
    ac: m.Vec(u8),
    ad: _,
    ae: [N]T,
    af: ptr((i32) -> i32),
    /* a double borrow is two prefix ops; `&&T` is not in the type grammar */
    ag: & &i32,
    ah: (i32),
    ai: (i32 or bool) or str,
    aj: Pair((i32, u8), [2]u8),
    ak: usize,
}

fn f(x: ptr const void, y: &[]u8) -> i64 or Err {
    return 0 as i64;
}

fn g(a: lifetime, v: ref(a, T)) -> own ptr const c_char;

fn h() -> (i32, i32) -> i32 {
    return 1 as i32 or 2;
}
